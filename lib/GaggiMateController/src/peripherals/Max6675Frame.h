#ifndef MAX6675FRAME_H
#define MAX6675FRAME_H

#include <cstdint>

// Pure decoding of one MAX6675 read, kept free of Arduino so it can be unit tested on the host
// (pio test -e native -f test_max6675_frame).
//
// MAX6675 datasheet, serial interface: one read is 16 bits, MSB first.
//   D15     dummy sign bit, always 0
//   D14..D3 temperature, 12 bits, 0.25 °C per count (0 .. 1023.75 °C)
//   D2      1 when the thermocouple input is open
//   D1      device ID, always 0
//   D0      three-state, not checked
namespace max6675 {

enum class Status : uint8_t {
    Ok,
    NoDevice,         // all ones or all zeros: no module answering, or SO not connected
    BadFrame,         // a bit that must be 0 is set
    OpenThermocouple, // the module reports the probe missing or broken
};

inline Status decode(uint16_t raw, float &celsius) {
    celsius = 0.0f;
    if (raw == 0xFFFFu || raw == 0x0000u)
        return Status::NoDevice;
    if (raw & 0x8002u)
        return Status::BadFrame;
    if (raw & 0x0004u)
        return Status::OpenThermocouple;
    celsius = static_cast<float>(raw >> 3) * 0.25f;
    return Status::Ok;
}

} // namespace max6675

#endif // MAX6675FRAME_H
