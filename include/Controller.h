#pragma once

#include <Arduino.h>

#include "Drivetrain.h"
#include "Electromagnet.h"
#include "LineSensor.h"
#include "Ultrasound.h"

class Controller {
public:
    void init();
    void update();
private:
    // TODO: Rename these to not give me an aneurysm when reading them.
    enum class State : uint8_t {
        INIT,
        ERROR,
        TRACKING,
        PICKING,
        TURN_HOME,
        DROPPING,
        TURN_CENTER
    };

    State state = State::INIT;
    State lastTurnState = State::TURN_CENTER;

    Drivetrain drivetrain;
    LineSensor line;
    Ultrasound sonar;
    Electromagnet magnet;

    // Timers! I love timers (I hate timers in C++ but I love timers everywhere else!).
    uint32_t
        lastSensorUpdate = 0,
        lastSonarUpdate = 0,
        centerTurnStartMs = 0;
    uint16_t lastDist = 0;

    void start();
    void stop();
    void followLine();
    uint16_t updateDistance();
};
