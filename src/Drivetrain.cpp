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

void Drivetrain::velocity(uint8_t speed, uint16_t angle, int8_t turn, bool drift) {
    const float rad = (static_cast<float>(angle) + 90.0f) * (PI / 180.0f);
    const float turnScale = (turn == 0) ? 1.0f : 0.5f;
    const float scaledSpeed = static_cast<float>(static_cast<uint8_t>(speed / sqrt(2.0f)));

    const float vx = scaledSpeed * sin(rad);
    const float vy = scaledSpeed * cos(rad);
    const float rot = static_cast<float>(turn);

    const float strafeLeft = (vx - vy) * turnScale;
    const float strafeRight = (vx + vy) * turnScale;
    const float spin = rot * turnScale;

    float m0, m1, m2, m3;
    if (drift) {
        m0 = strafeLeft;
        m1 = strafeRight;
        m2 = strafeLeft - spin * 2.0f;
        m3 = strafeRight + spin * 2.0f;
    } else {
        m0 = strafeLeft + spin;
        m1 = strafeRight - spin;
        m2 = strafeLeft - spin;
        m3 = strafeRight + spin;
    }

    motor(0, static_cast<int8_t>(m0));
    motor(1, static_cast<int8_t>(m1));
    motor(2, static_cast<int8_t>(m2));
    motor(3, static_cast<int8_t>(m3));
}
