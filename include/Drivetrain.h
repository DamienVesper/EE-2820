#pragma once

#include <Arduino.h>

class Drivetrain {
private:
    void motor(uint8_t idx, int16_t cmd);
public:
    void init();
    void stop();

    void velocity(uint8_t speed, int8_t angle, uint16_t driftAngle, bool drift);
};
