#pragma once

#include <Arduino.h>

class Drivetrain {
private:
    void motor(uint8_t idx, int16_t cmd);
public:
    void init();
    void stop();

    void velocity(uint8_t speed, uint16_t angle, int8_t turn, bool drift);
};
