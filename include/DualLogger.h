#pragma once
#include <Arduino.h>

class DualLogger : public Print {
public:
    using Print::write;
    size_t write(uint8_t value) override;
    size_t write(const uint8_t* data, size_t size) override;
    // Bounded, read-only snapshot of completed diagnostic lines.
    size_t monitorRead(uint32_t since, char* out, size_t capacity,
                       uint32_t& next, bool& dropped);
};
extern DualLogger Log;
