#include <Arduino.h>
#include "Config.h"
#include "Drivetrain.h"

void Drivetrain::motor(uint8_t i, int16_t cmd) {
    // Stolen from miniAuto tutorial. Hopefully it's correct.
    static constexpr bool direction[4] = {true, false, false, true};

    digitalWrite(Pins::MOTOR_DIR[i], cmd >= 0 ? direction[i] : !direction[i]);
    analogWrite(
        Pins::MOTOR_PWM[i],
        cmd == 0
            ? 0
            : static_cast<uint8_t>(map(abs(cmd), 0, 100, 50, 255))
    );
}

void Drivetrain::init() {
    for (uint8_t i = 0; i < 4; i++) {
        pinMode(Pins::MOTOR_PWM[i], OUTPUT);
        pinMode(Pins::MOTOR_DIR[i], OUTPUT);
        analogWrite(Pins::MOTOR_PWM[i], 0);
    }

    stop();
}

void Drivetrain::stop() {
    this->velocity(0, 0, 0, 0);
}

void Drivetrain::velocity(uint8_t speed, int8_t angle, uint16_t driftAngle, bool drift) {
    const float rad = driftAngle * (PI / 180.0f);
    const float vx = sin(rad);
    const float vy = cos(rad);

    const float baseSpeed = (speed / sqrt(2.0f)) * (angle == 0 ? 1.0f : 0.5f);

    const float strafeLeft  = baseSpeed * (vx - vy);
    const float strafeRight = baseSpeed * (vx + vy);

    const float rearGain = drift ? (1.0f + 2.0f * angle) : (1.0f + angle);

    motor(0, static_cast<int16_t>(strafeLeft));
    motor(1, static_cast<int16_t>(strafeRight));
    motor(2, static_cast<int16_t>(strafeLeft * rearGain));
    motor(3, static_cast<int16_t>(strafeRight * rearGain));
}
