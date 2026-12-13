#include "Max6675Thermocouple.h"
#include <Arduino.h>
#include <cmath>
#ifdef ARDUINO_ARCH_STM32
#include <GaggiuinoSafety.h>
#endif
#include <freertos/FreeRTOS.h>

Max6675Thermocouple::Max6675Thermocouple(const int csPin, const int misoPin, const int sckPin,
                                         const temperature_callback_t &callback,
                                         const temperature_error_callback_t &error_callback)
    : taskHandle(nullptr), csPin(csPin), misoPin(misoPin), sckPin(sckPin) {
    this->callback = callback;
    this->error_callback = error_callback;
}

float Max6675Thermocouple::read() {
#ifdef ARDUINO_ARCH_STM32
    coffee::Guard lock;
#endif
    return isErrorState() ? 0.0f : temperature;
}

bool Max6675Thermocouple::isErrorState() {
#ifdef ARDUINO_ARCH_STM32
    coffee::Guard lock;
    if (!valid || millis() - lastValidMs > 750)
        return true;
#endif
    return temperature <= 0 || errorCount >= MAX6675_MAX_ERRORS;
}

void Max6675Thermocouple::setup() {
    // Software SPI on our own pins, like Max31855Thermocouple: CS idles high (a conversion runs while CS is high),
    // SCK idles low.
    pinMode(csPin, OUTPUT);
    digitalWrite(csPin, HIGH);
    pinMode(sckPin, OUTPUT);
    digitalWrite(sckPin, LOW);
    pinMode(misoPin, INPUT);

    xTaskCreate(monitorTask, "Max6675Thermocouple::monitor", configMINIMAL_STACK_SIZE * 4, this, 1, &taskHandle);
}

// One 16-bit read. CS falling ends the conversion and puts D15 on SO; SO then changes on each SCK falling edge and
// is sampled while SCK is low. The module allows up to 4.3 MHz; 2 µs half periods keep this well below that.
// Runs outside coffee::Guard: it takes about 70 µs and touches no mains output.
uint16_t Max6675Thermocouple::readFrame() const {
    uint16_t raw = 0;
    digitalWrite(sckPin, LOW);
    digitalWrite(csPin, LOW);
    delayMicroseconds(2); // tCSS >= 100 ns
    for (int bit = 15; bit >= 0; --bit) {
        digitalWrite(sckPin, LOW);
        delayMicroseconds(2);
        if (digitalRead(misoPin))
            raw |= static_cast<uint16_t>(1u << bit);
        digitalWrite(sckPin, HIGH);
        delayMicroseconds(2);
    }
    digitalWrite(sckPin, LOW);
    digitalWrite(csPin, HIGH); // starts the next conversion
    return raw;
}

void Max6675Thermocouple::loop() {
    if (errorCount >= MAX6675_MAX_ERRORS || temperature > MAX_SAFE_TEMP) {
        ESP_LOGE(LOG_TAG, "Thermocouple failure! Error Count: %d, Temperature: %.2f\n", errorCount, temperature);
        error_callback();
        return;
    }
    // If buffer has been filled up, remove the previous result from the error count
    if (resultCount == MAX6675_ERROR_WINDOW) {
        errorCount -= resultBuffer[bufferIndex];
    } else {
        ++resultCount;
    }

    float temp = 0.0f;
    const uint16_t raw = readFrame();
    const max6675::Status status = max6675::decode(raw, temp);
    if (status != max6675::Status::Ok) {
        ESP_LOGE(LOG_TAG, "Failed to read temperature: status %d, frame 0x%04X\n", static_cast<int>(status), raw);
        temp = 0.0f;
    }

#ifdef ARDUINO_ARCH_STM32
    if (!std::isfinite(temp) || temp <= 0 || temp > MAX_SAFE_TEMP) {
        {
            coffee::Guard lock;
            if (valid) {
                ++coffee::generation[coffee::Boiler];
                coffee::boilerOff();
            }
            valid = false;
        }
        if (temp > MAX_SAFE_TEMP)
            error_callback();
        temp = 0.0f;
    }
#endif
    if (temp <= 0.0f) {
        ESP_LOGE(LOG_TAG, "Temperature reported below 0°C: %.2f\n", temp);
    }

    resultBuffer[bufferIndex] = temp <= 0.0f ? 1 : 0;
    errorCount += resultBuffer[bufferIndex];
    bufferIndex = (bufferIndex + 1) % MAX6675_ERROR_WINDOW;

    if (temp <= 0.0f)
        return;
#ifdef ARDUINO_ARCH_STM32
    {
        coffee::Guard lock;
        rawTemperature = temp;
        temperature = valid ? 0.2f * temp + 0.8f * temperature : temp;
        valid = true;
        lastValidMs = millis();
    }
#else
    temperature = 0.2f * temp + 0.8f * temperature;
#endif
    ESP_LOGV(LOG_TAG, "Updated temperature: %2f\n", temperature);
    callback(temperature);
}

[[noreturn]] void Max6675Thermocouple::monitorTask(void *arg) {
    TickType_t lastWake = xTaskGetTickCount();
    auto *thermocouple = static_cast<Max6675Thermocouple *>(arg);
    while (true) {
        thermocouple->loop();
#ifdef ARDUINO_ARCH_STM32
        coffee::heartbeat(coffee::ThermalTask);
#endif
        xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(MAX6675_UPDATE_INTERVAL));
    }
}
