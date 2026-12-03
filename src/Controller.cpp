#include <Arduino.h>

#include "Config.h"
#include "Controller.h"

void Controller::start() {
    magnet.init();
    // startTime = millis();

    digitalWrite(Pins::ONBOARD_LED, LOW);
    setState(State::TRACKING);
}

void Controller::stop() {
    drivetrain.stop();

    digitalWrite(Pins::ONBOARD_LED, HIGH);
    setState(State::ERROR);
}

void Controller::update() {
    uint32_t now = millis();
    uint16_t dist = 0;

    // Update ultrasonic distance.
    if (now - lastSonarUpdate >= Sensors::US_INTERVAL) {
        lastSonarUpdate = now;
        dist = sonar.getDistance();
    }

    // Update line following sensor.
    if (now - lastSensorUpdate >= Sensors::UPDATE_INTERVAL) {    
        if (line.update()) lastSensorUpdate = now;
    }

    switch (state) {
        case State::TRACKING: {
            followLine();
            if (line.ch1 == line.ch4 == 1) {
                state = lastTurnState == State::TURN_CENTER
                    ? State::PICKING
                    : State::DROPPING;
            }
            break;
        }
        case State::PICKING: {
            if (dist > 1e3) {
                // abort abort abort! do the wiggle wiggle!
                // state = State::SEARCHING;
                // break;
            }

            while (dist > 20) {
                // PICK DAT SHIT UP FR just at a slower speed
                drivetrain.velocity(50, 0, 0, 0);
                magnet.start();
            }

            drivetrain.stop();
            break;
        }
        case State::DROPPING: {
            // move a little forward
            drivetrain.velocity(50, 0, 0, 0);
            delay(2e3);

            // stop and drop le magnet
            drivetrain.stop();
            magnet.stop();

            // HIT THE 180 LETS GTFO
            state = State::TURN_CENTER;
            break;
        }
        case State::TURN_ARENA: {
            drivetrain.velocity(80, -65, 0, 0);
            // U HAUL FULL 180
            break;
        }
        case State::TURN_CENTER: {
            // PENSKE TRUCK RENTAL OTHER 180
            break;
        }
        case State::ERROR:
        case State::INIT:
            // literally just to make clangd shut up
        break;
    }


    if (buttonPressed()) {
        if (state == State::WAIT_START || state == State::COMPLETE) start();
        else if (state != State::FAULT) {
            drivetrain.stop();
            setState(State::WAIT_START);
        } 
    }

    if (state == State::WAIT_START || state == State::COMPLETE || state == State::FAULT) {
        drivetrain.stop();
        return;
    }

    // if (now - startTime > Motion::MISSION_TIMEOUT) {
    //     stop();
    //     return;
    // }

    const bool moveState = (
        state == State::ACQUIRE_TAPE
        || state == State::FOLLOW_TAPE_OUT
        || state == State::CENTER_APPROACH
        || state == State::RETURN_TO_TAPE
        || state == State::FOLLOW_TAPE_HOME
        || state == State::HOME_APPROACH
    );

    if (moveState && checkForObstacles()) {
        memoryState = state;
        drivetrain.stop();

        // pickupTime = now;
        // clearTime = 0;

        setState(State::OBSTACLE_PAUSE);
        return;
    }

    switch (state) {
        case State::ACQUIRE_TAPE:
            drivetrain.fwd(Motion::ACQUIRE_SPEED);
            if (now - lastSensorUpdate >= Sensors::UPDATE_INTERVAL) {
                lastSensorUpdate = now;
                line.update();

                if (line.ch2 && line.ch3) {
                    drivetrain.stop();
                    setState(State::FOLLOW_TAPE_OUT);
                }

                // if (now - )
            }
    }
}

void Controller::followLine() {
    const uint8_t lineState = (line.ch2 ? 0b10 : 0b00) | (line.ch3 ? 0b01 : 0b00);
    switch (lineState) {
        case 0b00:
        case 0b11:
            drivetrain.velocity(80, 0, 0, 0);
            break;
        case 0b01:
            drivetrain.velocity(80, -65, 0, 0);
            break;
        case 0b10:
            drivetrain.velocity(80, 65, 0, 0);
            break;
    }
}
