#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <opencv2/core.hpp>

/**
 * Configuration management for servo-control
 * Loads settings from config file or environment variables
 */
class Config {
public:
    // Singleton access
    static Config& getInstance();

    // Configuration loading
    void loadFromFile(const std::string& configPath);
    void loadFromEnvironment();
    void setDefaults();

    // Getter methods with type safety
    std::string getString(const std::string& key, const std::string& defaultValue = "");
    int getInt(const std::string& key, int defaultValue = 0);
    float getFloat(const std::string& key, float defaultValue = 0.0f);
    bool getBool(const std::string& key, bool defaultValue = false);

    // Servo configuration
    struct ServoConfig {
        int azimuthPin;      // GPIO pin for azimuth servo
        int altitudePin;     // GPIO pin for altitude servo
        int minPulseWidth;   // Minimum pulse width (microseconds)
        int maxPulseWidth;   // Maximum pulse width (microseconds)
        float minAngle;      // Minimum angle (degrees)
        float maxAngle;      // Maximum angle (degrees)
    };

    // Camera configuration
    struct CameraConfig {
        int width;
        int height;
        int fps;
        bool useLibcamera;   // True to prefer libcamera, fall back to OpenCV
        std::string cameraId;
    };

    // Vision algorithm configuration
    struct VisionConfig {
        // HSV blob tracking
        cv::Scalar hsvLow;
        cv::Scalar hsvHigh;
        float minBlobArea;
        float maxBlobArea;

        // ArUco detection
        int arucoDict;       // ArUco dictionary ID
        float arucoMarkerSize;

        // MediaPipe
        bool enableMediaPipe;
        float confidenceThreshold;
    };

    // API configuration
    struct APIConfig {
        int port;
        std::string host;
        bool enableSSL;
        std::string certPath;
    };

    // Tracking configuration
    struct TrackingConfig {
        bool trackBlobs;
        bool trackAruco;
        bool trackPose;
        float trackingUpdateThreshold;  // Pixels to move before updating
        std::string csvOutputPath;
    };

    // Getters for config structs
    ServoConfig getServoConfig() const;
    CameraConfig getCameraConfig() const;
    VisionConfig getVisionConfig() const;
    APIConfig getAPIConfig() const;
    TrackingConfig getTrackingConfig() const;

private:
    Config();
    ~Config() = default;

    // Prevent copying
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;

    std::unordered_map<std::string, std::string> configMap;

    // Helper methods for parsing
    cv::Scalar parseScalar(const std::string& str);
    std::vector<std::string> split(const std::string& str, char delimiter);
};
