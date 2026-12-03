#include <Arduino.h>

#include "Config.h"
#include "Controller.h"

void Controller::init() {
    magnet.init();

    // digitalWrite(Pins::ONBOARD_LED, LOW);
    sonar.setRGB(0, 0, 255);
}

void Controller::start() {
    state = State::TRACKING;
    sonar.setRGB(0, 255, 0);
}

void Controller::stop() {
    state = State::ERROR;
    drivetrain.stop();

    // digitalWrite(Pins::ONBOARD_LED, HIGH);
    sonar.setRGB(0, 255, 0);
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
    line.update();

    switch (state) {
        case State::TRACKING: {
            followLine();

            if (line.ch1 == 1 && line.ch4 == 1 && lastTurnState == State::TURN_CENTER) state = State::DROPPING;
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
            drivetrain.stop();

            if (digitalRead(Pins::BUTTON) == LOW) {
                delay(20);
                if (digitalRead(Pins::BUTTON) == LOW) {
                    Serial.println("Start button pressed.");

                    if (state == State::ERROR) state = State::INIT;
                    else if (state == State::INIT) this->start();

                    while (digitalRead(Pins::BUTTON) == LOW) delay(10);            
                }
            }
        break;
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
