#include "servo_control.h"
#include "logging.h"
#include <pigpio.h>
#include <cmath>

ServoController::ServoController(int azPin, int altPin, int minPulse, int maxPulse,
                                 float minAngle, float maxAngle)
    : azimuthPin(azPin), altitudePin(altPin),
      minPulseWidth(minPulse), maxPulseWidth(maxPulse),
      minAngle(minAngle), maxAngle(maxAngle),
      currentAzimuth(0.0f), currentAltitude(0.0f),
      initialized(false) {
}

ServoController::~ServoController() {
    shutdown();
}

bool ServoController::initialize() {
    if (initialized) {
        return true;
    }

    // Initialize pigpio
    if (gpioInitialise() < 0) {
        LOG_ERROR("Failed to initialize pigpio");
        return false;
    }

    LOG_INFO("pigpio initialized successfully");

    // Set servo pins as outputs with PWM
    gpioSetMode(azimuthPin, PI_OUTPUT);
    gpioSetMode(altitudePin, PI_OUTPUT);

    // Set PWM frequency (50 Hz is typical for servos)
    gpioSetPWMfrequency(azimuthPin, 50);
    gpioSetPWMfrequency(altitudePin, 50);

    LOG_INFO("Servo pins configured: AZ=" + std::to_string(azimuthPin) +
             " ALT=" + std::to_string(altitudePin));

    initialized = true;
    return true;
}

bool ServoController::setAngles(float azimuth, float altitude) {
    if (!initialized) {
        LOG_WARNING("ServoController not initialized");
        return false;
    }

    azimuth = clampAngle(azimuth);
    altitude = clampAngle(altitude);

    int azPulse = angleToPulseWidth(azimuth);
    int altPulse = angleToPulseWidth(altitude);

    gpioPWM(azimuthPin, azPulse);
    gpioPWM(altitudePin, altPulse);

    currentAzimuth = azimuth;
    currentAltitude = altitude;

    return true;
}

bool ServoController::setAzimuth(float angle) {
    return setAngles(angle, currentAltitude);
}

bool ServoController::setAltitude(float angle) {
    return setAngles(currentAzimuth, angle);
}

float ServoController::getAzimuth() const {
    return currentAzimuth;
}

float ServoController::getAltitude() const {
    return currentAltitude;
}

int ServoController::angleToPulseWidth(float angle) const {
    float normalized = (angle - minAngle) / (maxAngle - minAngle);
    normalized = std::max(0.0f, std::min(1.0f, normalized));
    return minPulseWidth + static_cast<int>(normalized * (maxPulseWidth - minPulseWidth));
}

float ServoController::clampAngle(float angle) const {
    return std::max(minAngle, std::min(maxAngle, angle));
}

void ServoController::shutdown() {
    if (initialized) {
        // Stop PWM signals
        gpioPWM(azimuthPin, 0);
        gpioPWM(altitudePin, 0);

        // Terminate pigpio
        gpioTerminate();

        LOG_INFO("ServoController shutdown complete");
        initialized = false;
    }
}

bool ServoController::isInitialized() const {
    return initialized;
}
