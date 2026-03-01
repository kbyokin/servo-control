#pragma once

#include <memory>

/**
 * Servo motor control via pigpio
 * Handles PWM control for azimuth and altitude servos
 */
class ServoController {
public:
    /**
     * Constructor
     * @param azPin GPIO pin for azimuth servo
     * @param altPin GPIO pin for altitude servo
     * @param minPulse Minimum pulse width in microseconds
     * @param maxPulse Maximum pulse width in microseconds
     * @param minAngle Minimum servo angle in degrees
     * @param maxAngle Maximum servo angle in degrees
     */
    ServoController(int azPin, int altPin, int minPulse, int maxPulse,
                    float minAngle, float maxAngle);

    ~ServoController();

    /**
     * Initialize pigpio and servo pins
     * @return true if successful, false otherwise
     */
    bool initialize();

    /**
     * Set servo angles
     * @param azimuth Azimuth angle in degrees (0-360)
     * @param altitude Altitude angle in degrees (typically -90 to 90)
     * @return true if successful
     */
    bool setAngles(float azimuth, float altitude);

    /**
     * Set azimuth angle only
     * @param angle Angle in degrees
     * @return true if successful
     */
    bool setAzimuth(float angle);

    /**
     * Set altitude angle only
     * @param angle Angle in degrees
     * @return true if successful
     */
    bool setAltitude(float angle);

    /**
     * Get current azimuth angle
     * @return Angle in degrees
     */
    float getAzimuth() const;

    /**
     * Get current altitude angle
     * @return Angle in degrees
     */
    float getAltitude() const;

    /**
     * Convert angle to pulse width
     * @param angle Angle in degrees
     * @return Pulse width in microseconds
     */
    int angleToPulseWidth(float angle) const;

    /**
     * Cleanup and stop servo control
     */
    void shutdown();

    /**
     * Check if initialized
     * @return true if initialized successfully
     */
    bool isInitialized() const;

private:
    int azimuthPin;
    int altitudePin;
    int minPulseWidth;
    int maxPulseWidth;
    float minAngle;
    float maxAngle;
    float currentAzimuth;
    float currentAltitude;
    bool initialized;

    /**
     * Clamp angle within valid range
     * @param angle Angle to clamp
     * @return Clamped angle
     */
    float clampAngle(float angle) const;
};
