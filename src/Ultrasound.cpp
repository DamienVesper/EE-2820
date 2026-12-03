#include <Arduino.h>
#include <Wire.h>

#include "Config.h"
#include "Ultrasound.h"

void Ultrasound::init() {
    Wire.beginTransmission(Sensors::US_ADDR);

    Wire.write(Sensors::US_LED_MODE_REG);
    Wire.write(0x00);

    Wire.endTransmission();
}

uint16_t Ultrasound::getDistance() {
    uint8_t buf[2] = {0, 0};

    Wire.beginTransmission(Sensors::US_ADDR);
    Wire.write(Sensors::US_DIST_REG);
    if (Wire.endTransmission() != 0) {
        return 0;
    }

    const uint8_t requested = 2;
    const uint8_t received = Wire.requestFrom(Sensors::US_ADDR, requested);
    if (received < requested || Wire.available() < requested) {
        while (Wire.available() > 0) {
            Wire.read();
        }
        return 0;
    }

    buf[0] = static_cast<uint8_t>(Wire.read());
    buf[1] = static_cast<uint8_t>(Wire.read());

    this->distance = (static_cast<uint16_t>(buf[0]) << 8) | static_cast<uint16_t>(buf[1]);
    return this->distance;
}

uint16_t Ultrasound::avgDistance() {
    uint32_t sum = 0;
    for (uint8_t i = 0; i + 1 < Sensors::US_CACHE_SIZE; ++i) {
        this->cache[i] = this->cache[i + 1];
        sum += this->cache[i];
    }

    const uint16_t current = this->getDistance();
    this->cache[Sensors::US_CACHE_SIZE - 1] = current;
    sum += current;

    return static_cast<uint16_t>(sum / Sensors::US_CACHE_SIZE);
}

bool Ultrasound::setRGB(uint8_t r, uint8_t g, uint8_t b) {
    Wire.beginTransmission(Sensors::US_ADDR);
    Wire.write(Sensors::US_LED_REG);

    Wire.write(r);
    Wire.write(g);
    Wire.write(b);

    Wire.write(r);
    Wire.write(g);
    Wire.write(b);

    return !Wire.endTransmission();
}
