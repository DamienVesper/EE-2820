#include <Arduino.h>
#include <Wire.h>

#include "Config.h"
#include "Controller.h"

void Controller::init() {
    Wire.begin();

    Wire.beginTransmission(Sensors::US_ADDR);
    Wire.write(0x02);  // LED mode register
    Wire.write(0x00);  // Solid-color mode
    Wire.endTransmission();

    magnet.init();
    pinMode(Pins::BUTTON, INPUT);

    drivetrain.init();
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
    sonar.setRGB(255, 0, 0);
}

void Controller::update() {
    uint16_t dist = updateDistance();

    // Update line following sensor.
    line.update();

    switch (state) {
        case State::TRACKING: {
            sonar.setRGB(255, 165, 0);
            followLine();

            if (line.ch1 == 1 && line.ch4 == 1 && lastTurnState == State::TURN_CENTER) state = State::DROPPING;
            // else if (dist > 1e3 && lastTurnState == State::TURN_HOME) state = State::TURN_HOME; // give up lmao
            else if (dist < 100) state = State::PICKING;
            break;
        }
        case State::PICKING: {
            sonar.setRGB(255, 255, 0);
            // if (dist > 1e3) {
            //     state = State::TURN_HOME;
            //     magnet.stop();
            //     break;

            //     // abort abort abort! do the wiggle wiggle!
            //     // state = State::SEARCHING;
            //     // break;
            // }

            magnet.start();

            while (dist > 20) {
                dist = updateDistance();

                // PICK DAT SHIT UP FR just at a slower speed
                drivetrain.velocity(50, 0, 0, 0);
                if (dist > 1e3) break;
            }

            delay(50);

            state = State::TURN_HOME;
            drivetrain.stop();
            break;
        }
        case State::DROPPING: {
            sonar.setRGB(0, 255, 255);

            // move a little forward
            drivetrain.velocity(50, 0, 0, 0);
            delay(1e3);

            // stop and drop le magnet
            drivetrain.stop();
            magnet.stop();

            // move a little backward.
            drivetrain.velocity(50, 180, 0, 0);
            delay(250);

            // HIT THE 180 LETS GTFO
            state = State::TURN_CENTER;
            break;
        }
        case State::TURN_HOME: {
            sonar.setRGB(160, 0, 255);

            // U HAUL FULL 180
            drivetrain.velocity(0, 0, -65, 0);
            delay(500);

            lastTurnState = State::TURN_HOME;
            // state = State::TRACKING;
            break;
        }
        case State::TURN_CENTER: {
            sonar.setRGB(255, 25, 247);

            lastTurnState = State::TURN_CENTER;

            // PENSKE TRUCK RENTAL OTHER 180
            drivetrain.velocity(0, 0, 65, 0);
            delay(500);
            drivetrain.stop();

            state = State::TRACKING;
            break;
        }
        case State::ERROR:
        case State::INIT:
            drivetrain.stop();
            if (state == State::ERROR) this->stop();

            if (analogRead(Pins::BUTTON) < 1) {
                delay(20);
                if (analogRead(Pins::BUTTON) < 1) {
                    Serial.println("Start button pressed.");

                    if (state == State::ERROR) state = State::INIT;
                    else if (state == State::INIT) this->start();

                    while (analogRead(Pins::BUTTON) < 1) delay(10);            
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
            drivetrain.velocity(80, 0, -65, 0);
            break;
        case 0b10:
            drivetrain.velocity(80, 0, 65, 0);
            break;
    }
}

uint16_t Controller::updateDistance() {
    const uint32_t now = millis();
    if (now - lastSonarUpdate >= Sensors::US_INTERVAL) {
        lastSonarUpdate = now;
        lastDist = sonar.getDistance();
    }
    return lastDist;
}
