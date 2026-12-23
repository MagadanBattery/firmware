#pragma once
#include <stdint.h>

namespace BoardPins {
constexpr uint8_t kOneWire = 4;
constexpr uint8_t kHeaterZone1 = 5; // LEFT
constexpr uint8_t kHeaterZone2 = 6; // RIGHT
constexpr uint8_t kHeaterZone3 = 7; // BOTTOM
constexpr uint8_t kI2cSda = 8;
constexpr uint8_t kI2cScl = 9;
constexpr uint8_t kUsbEnable = 15;  // remain Hi-Z until circuit is verified
constexpr uint8_t kServiceButton = 0;
constexpr uint8_t kHeaterPins[3] = {kHeaterZone1, kHeaterZone2, kHeaterZone3};
}
