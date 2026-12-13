#ifndef MAX6675THERMOCOUPLE_H
#define MAX6675THERMOCOUPLE_H

#include "Max6675Frame.h"
#include "TemperatureSensor.h"
#include <array>
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <functional>

// Thermocouple amplifier of the Gaggiuino Lego (component) build: a MAX6675 module on the same three pins the
// PCB v3.0 uses for its MAX31855 (Lego schematic rev 3.10: SO, CS, SCK). Error windows, the fault callbacks and,
// on STM32, the boiler interlock behave exactly like Max31855Thermocouple; only the bus read and the frame format
// differ.
//
// The MAX6675 converts for up to 220 ms after CS rises, and pulling CS low aborts a running conversion, so it must
// not be polled faster than that. 250 ms leaves the margin and matches the MAX31855 cadence the heater is tuned for.
constexpr int MAX6675_UPDATE_INTERVAL = 250;
static_assert(MAX6675_UPDATE_INTERVAL >= 220, "MAX6675 needs 220 ms per conversion");
constexpr int MAX6675_ERROR_WINDOW = 20;
constexpr float MAX6675_MAX_ERROR_RATE = 0.5f;
constexpr int MAX6675_MAX_ERRORS = static_cast<int>(static_cast<float>(MAX6675_ERROR_WINDOW) * MAX6675_MAX_ERROR_RATE);

class Max6675Thermocouple : public TemperatureSensor {
  public:
    using temperature_callback_t = std::function<void(float)>;
    using temperature_error_callback_t = std::function<void()>;

    Max6675Thermocouple(int csPin, int misoPin, int sckPin, const temperature_callback_t &callback,
                        const temperature_error_callback_t &error_callback);
    float read() override;
#ifdef ARDUINO_ARCH_STM32
    float safetyTemperature() override { return rawTemperature; }
#endif
    bool isErrorState() override;

    void setup() override;
    void loop();

  private:
    uint16_t readFrame() const;

    xTaskHandle taskHandle;

    int errorCount = 0;
    std::array<int, MAX6675_ERROR_WINDOW> resultBuffer{};
    size_t resultCount = 0;
    size_t bufferIndex = 0;

#ifdef ARDUINO_ARCH_STM32
    uint32_t lastValidMs = 0;
    bool valid = false;
    float rawTemperature = 0;
#endif
    float temperature = .0f;

    int csPin = 0;
    int misoPin = 0;
    int sckPin = 0;

    temperature_callback_t callback;
    temperature_error_callback_t error_callback;

    const char *LOG_TAG = "Max6675Thermocouple";
    [[noreturn]] static void monitorTask(void *arg);
};

#endif // MAX6675THERMOCOUPLE_H
