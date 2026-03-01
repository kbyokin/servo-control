#include "config.h"
#include <fstream>
#include <sstream>
#include <cstdlib>

Config& Config::getInstance() {
    static Config instance;
    return instance;
}

Config::Config() {
    setDefaults();
}

void Config::setDefaults() {
    // Servo defaults
    configMap["servo.az_pin"] = "17";
    configMap["servo.alt_pin"] = "27";
    configMap["servo.min_pulse"] = "1000";
    configMap["servo.max_pulse"] = "2000";
    configMap["servo.min_angle"] = "0";
    configMap["servo.max_angle"] = "360";

    // Camera defaults
    configMap["camera.width"] = "640";
    configMap["camera.height"] = "480";
    configMap["camera.fps"] = "30";
    configMap["camera.use_libcamera"] = "true";
    configMap["camera.id"] = "0";

    // HSV color tracking (red color range)
    configMap["vision.hsv_low"] = "0,100,100";
    configMap["vision.hsv_high"] = "10,255,255";
    configMap["vision.min_blob_area"] = "100";
    configMap["vision.max_blob_area"] = "100000";

    // ArUco
    configMap["vision.aruco_dict"] = "10";  // DICT_6X6_250
    configMap["vision.aruco_marker_size"] = "0.05";

    // MediaPipe
    configMap["vision.enable_mediapipe"] = "true";
    configMap["vision.confidence_threshold"] = "0.5";

    // API
    configMap["api.port"] = "8000";
    configMap["api.host"] = "0.0.0.0";
    configMap["api.enable_ssl"] = "false";

    // Tracking
    configMap["tracking.track_blobs"] = "true";
    configMap["tracking.track_aruco"] = "false";
    configMap["tracking.track_pose"] = "false";
    configMap["tracking.update_threshold"] = "20";
    configMap["tracking.csv_output_path"] = "./tracking_data.csv";
}

void Config::loadFromFile(const std::string& configPath) {
    std::ifstream file(configPath);
    if (!file.is_open()) {
        return;  // Keep defaults
    }

    std::string line;
    while (std::getline(file, line)) {
        // Skip comments and empty lines
        if (line.empty() || line[0] == '#') continue;

        size_t delim = line.find('=');
        if (delim == std::string::npos) continue;

        std::string key = line.substr(0, delim);
        std::string value = line.substr(delim + 1);

        // Trim whitespace
        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t") + 1);

        configMap[key] = value;
    }
    file.close();
}

void Config::loadFromEnvironment() {
    // Load from environment variables with prefix SERVO_
    const char* azPin = std::getenv("SERVO_AZ_PIN");
    if (azPin) configMap["servo.az_pin"] = azPin;

    const char* altPin = std::getenv("SERVO_ALT_PIN");
    if (altPin) configMap["servo.alt_pin"] = altPin;

    const char* apiPort = std::getenv("SERVO_API_PORT");
    if (apiPort) configMap["api.port"] = apiPort;

    const char* configFile = std::getenv("SERVO_CONFIG_FILE");
    if (configFile) {
        loadFromFile(configFile);
    }
}

std::string Config::getString(const std::string& key, const std::string& defaultValue) {
    auto it = configMap.find(key);
    return (it != configMap.end()) ? it->second : defaultValue;
}

int Config::getInt(const std::string& key, int defaultValue) {
    auto it = configMap.find(key);
    if (it != configMap.end()) {
        try {
            return std::stoi(it->second);
        } catch (...) {
            return defaultValue;
        }
    }
    return defaultValue;
}

float Config::getFloat(const std::string& key, float defaultValue) {
    auto it = configMap.find(key);
    if (it != configMap.end()) {
        try {
            return std::stof(it->second);
        } catch (...) {
            return defaultValue;
        }
    }
    return defaultValue;
}

bool Config::getBool(const std::string& key, bool defaultValue) {
    auto it = configMap.find(key);
    if (it != configMap.end()) {
        const std::string& value = it->second;
        return (value == "true" || value == "1" || value == "yes");
    }
    return defaultValue;
}

Config::ServoConfig Config::getServoConfig() const {
    Config& self = const_cast<Config&>(*this);
    ServoConfig config;
    config.azimuthPin = self.getInt("servo.az_pin", 17);
    config.altitudePin = self.getInt("servo.alt_pin", 27);
    config.minPulseWidth = self.getInt("servo.min_pulse", 1000);
    config.maxPulseWidth = self.getInt("servo.max_pulse", 2000);
    config.minAngle = self.getFloat("servo.min_angle", 0.0f);
    config.maxAngle = self.getFloat("servo.max_angle", 360.0f);
    return config;
}

Config::CameraConfig Config::getCameraConfig() const {
    Config& self = const_cast<Config&>(*this);
    CameraConfig config;
    config.width = self.getInt("camera.width", 640);
    config.height = self.getInt("camera.height", 480);
    config.fps = self.getInt("camera.fps", 30);
    config.useLibcamera = self.getBool("camera.use_libcamera", true);
    config.cameraId = self.getString("camera.id", "0");
    return config;
}

Config::VisionConfig Config::getVisionConfig() const {
    Config& self = const_cast<Config&>(*this);
    VisionConfig config;
    config.hsvLow = self.parseScalar(self.getString("vision.hsv_low", "0,100,100"));
    config.hsvHigh = self.parseScalar(self.getString("vision.hsv_high", "10,255,255"));
    config.minBlobArea = self.getFloat("vision.min_blob_area", 100.0f);
    config.maxBlobArea = self.getFloat("vision.max_blob_area", 100000.0f);
    config.arucoDict = self.getInt("vision.aruco_dict", 10);
    config.arucoMarkerSize = self.getFloat("vision.aruco_marker_size", 0.05f);
    config.enableMediaPipe = self.getBool("vision.enable_mediapipe", true);
    config.confidenceThreshold = self.getFloat("vision.confidence_threshold", 0.5f);
    return config;
}

Config::APIConfig Config::getAPIConfig() const {
    Config& self = const_cast<Config&>(*this);
    APIConfig config;
    config.port = self.getInt("api.port", 8000);
    config.host = self.getString("api.host", "0.0.0.0");
    config.enableSSL = self.getBool("api.enable_ssl", false);
    config.certPath = self.getString("api.cert_path", "");
    return config;
}

Config::TrackingConfig Config::getTrackingConfig() const {
    Config& self = const_cast<Config&>(*this);
    TrackingConfig config;
    config.trackBlobs = self.getBool("tracking.track_blobs", true);
    config.trackAruco = self.getBool("tracking.track_aruco", false);
    config.trackPose = self.getBool("tracking.track_pose", false);
    config.trackingUpdateThreshold = self.getFloat("tracking.update_threshold", 20.0f);
    config.csvOutputPath = self.getString("tracking.csv_output_path", "./tracking_data.csv");
    return config;
}

cv::Scalar Config::parseScalar(const std::string& str) {
    auto parts = split(str, ',');
    if (parts.size() >= 3) {
        try {
            return cv::Scalar(std::stof(parts[0]), std::stof(parts[1]), std::stof(parts[2]));
        } catch (...) {
            return cv::Scalar(0, 0, 0);
        }
    }
    return cv::Scalar(0, 0, 0);
}

std::vector<std::string> Config::split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}
