// MAX6675 frame decoding for the Gaggiuino Lego build: pio test -e native -f test_max6675_frame.

#include <cstdint>
#include <unity.h>

#include "peripherals/Max6675Frame.h"

using max6675::Status;

// Builds a frame the way the datasheet lays it out: 12-bit count in D14..D3, open-input flag in D2.
static uint16_t frame(uint16_t count, bool open = false) {
    return static_cast<uint16_t>((count & 0x0FFFu) << 3) | (open ? 0x0004u : 0u);
}

void setUp() {}
void tearDown() {}

static void test_room_temperature() {
    float c = -1.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Ok), static_cast<int>(max6675::decode(frame(88), c))); // 22.00 °C
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 22.0f, c);
}

static void test_brew_temperature_quarter_degrees() {
    float c = 0.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Ok), static_cast<int>(max6675::decode(frame(373), c))); // 93.25 °C
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 93.25f, c);
}

static void test_full_scale() {
    float c = 0.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Ok), static_cast<int>(max6675::decode(frame(0x0FFF), c)));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1023.75f, c);
}

static void test_open_thermocouple() {
    float c = 5.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::OpenThermocouple),
                      static_cast<int>(max6675::decode(frame(88, true), c)));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, c);
}

static void test_no_device() {
    float c = 5.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::NoDevice), static_cast<int>(max6675::decode(0xFFFF, c)));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, c);
    TEST_ASSERT_EQUAL(static_cast<int>(Status::NoDevice), static_cast<int>(max6675::decode(0x0000, c)));
}

static void test_reserved_bits_must_be_zero() {
    float c = 5.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::BadFrame),
                      static_cast<int>(max6675::decode(static_cast<uint16_t>(frame(88) | 0x8000u), c))); // D15
    TEST_ASSERT_EQUAL(static_cast<int>(Status::BadFrame),
                      static_cast<int>(max6675::decode(static_cast<uint16_t>(frame(88) | 0x0002u), c))); // D1
    TEST_ASSERT_EQUAL_FLOAT(0.0f, c);
}

static void test_three_state_bit_ignored() {
    float c = 0.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::Ok),
                      static_cast<int>(max6675::decode(static_cast<uint16_t>(frame(88) | 0x0001u), c)));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 22.0f, c);
}

// The MAX6675 flags an open input in D2 (the MAX31855 uses D0); D0 alone must not be read as a fault.
static void test_d2_is_the_open_flag() {
    float c = 0.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(Status::OpenThermocouple),
                      static_cast<int>(max6675::decode(0x0004u | (100u << 3), c)));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_room_temperature);
    RUN_TEST(test_brew_temperature_quarter_degrees);
    RUN_TEST(test_full_scale);
    RUN_TEST(test_open_thermocouple);
    RUN_TEST(test_no_device);
    RUN_TEST(test_reserved_bits_must_be_zero);
    RUN_TEST(test_three_state_bit_ignored);
    RUN_TEST(test_d2_is_the_open_flag);
    return UNITY_END();
}
