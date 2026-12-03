#include "Controller.h"

Controller controller;

/**
 * @brief Called once at the beginning of program invocation. 
 */
void setup() {
    Serial.begin(115200);

    controller.init();
}

/**
 * @brief Called repeatedly throughout the lifetime of the program.
 */
void loop() {
    controller.update();
}
