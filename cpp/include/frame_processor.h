#pragma once

#include <opencv2/core.hpp>
#include <memory>
#include "blob_tracker.h"
#include "aruco_detector.h"
#include "mediapipe_wrapper.h"
#include "servo_control.h"
#include "config.h"
#include <fstream>

/**
 * Unified frame processing pipeline
 * Orchestrates blob tracking, ArUco detection, and pose estimation
 */
class FrameProcessor {
public:
    /**
     * Constructor
     * @param servoController Servo controller instance
     * @param config Configuration
     */
    FrameProcessor(std::shared_ptr<ServoController> servoController,
                   const Config& config);

    /**
     * Process frame with all enabled algorithms
     * @param frame Input frame
     * @return Processed frame with visualizations
     */
    cv::Mat processFrame(const cv::Mat& frame);

    /**
     * Get tracking results
     */
    struct TrackingResults {
        bool blobDetected;
        float blobX, blobY;
        std::vector<std::pair<float, float>> blobPositions;

        bool arucoDetected;
        std::map<int, cv::Point2f> arucoMarkers;

        bool poseDetected;
        std::vector<MediaPipeWrapper::PoseLandmark> poseLandmarks;

        // Servo state
        float azimuthError;
        float altitudeError;
        float azimuthCommand;
        float altitudeCommand;
    };

    /**
     * Get last tracking results
     * @return Tracking results from last frame
     */
    TrackingResults getLastResults() const;

    /**
     * Get FPS counter
     * @return Frames per second
     */
    float getFPS() const;

    /**
     * Log tracking data to CSV
     * @param results Tracking results to log
     */
    void logResults(const TrackingResults& results);

private:
    std::shared_ptr<ServoController> servoController;
    std::shared_ptr<BlobTracker> blobTracker;
    std::shared_ptr<ArucoDetector> arucoDetector;
    std::shared_ptr<MediaPipeWrapper> mediaPipeWrapper;

    Config::TrackingConfig trackingConfig;
    Config::CameraConfig cameraConfig;

    TrackingResults lastResults;
    std::ofstream csvFile;

    // FPS calculation
    std::chrono::steady_clock::time_point lastFrameTime;
    float fps;
    int frameCount;
    std::chrono::steady_clock::time_point fpsStartTime;

    /**
     * Calculate angular distance from center
     * @param pixelCoord Pixel coordinate
     * @param imageSize Image size
     * @param fov Field of view in degrees
     * @return Angular error in degrees
     */
    float calculateAngularError(float pixelCoord, float imageSize, float fov) const;

    /**
     * Update servo position based on error
     * @param xError Horizontal error
     * @param yError Vertical error
     * @param updateThreshold Minimum error to trigger servo update
     */
    void updateServoPosition(float xError, float yError, float updateThreshold);

    /**
     * Initialize CSV logging
     */
    void initializeCSVLogging();

    /**
     * Update FPS counter
     */
    void updateFPS();
};
