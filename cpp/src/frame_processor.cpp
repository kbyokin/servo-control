#include "frame_processor.h"
#include "logging.h"
#include <opencv2/imgproc.hpp>
#include <fstream>
#include <iomanip>
#include <sstream>

FrameProcessor::FrameProcessor(std::shared_ptr<ServoController> servoController,
                               const Config& config)
    : servoController(servoController), fps(0.0f), frameCount(0),
      fpsStartTime(std::chrono::steady_clock::now()) {

    trackingConfig = config.getTrackingConfig();
    cameraConfig = config.getCameraConfig();

    auto visionConfig = config.getVisionConfig();

    // Initialize tracking modules
    if (trackingConfig.trackBlobs) {
        blobTracker = std::make_shared<BlobTracker>(
            visionConfig.hsvLow, visionConfig.hsvHigh,
            visionConfig.minBlobArea, visionConfig.maxBlobArea);
        LOG_INFO("Blob tracker initialized");
    }

    if (trackingConfig.trackAruco) {
        arucoDetector = std::make_shared<ArucoDetector>(
            visionConfig.arucoDict, visionConfig.arucoMarkerSize);
        LOG_INFO("ArUco detector initialized");
    }

    if (trackingConfig.trackPose) {
        mediaPipeWrapper = std::make_shared<MediaPipeWrapper>(visionConfig.confidenceThreshold);
        if (mediaPipeWrapper->initialize()) {
            LOG_INFO("MediaPipe wrapper initialized");
        } else {
            LOG_WARNING("MediaPipe initialization failed, pose detection disabled");
            mediaPipeWrapper = nullptr;
        }
    }

    initializeCSVLogging();
    lastFrameTime = std::chrono::steady_clock::now();
}

cv::Mat FrameProcessor::processFrame(const cv::Mat& frame) {
    if (frame.empty()) {
        return frame;
    }

    lastResults = TrackingResults{};

    // Detect blobs
    if (blobTracker) {
        auto blobs = blobTracker->detectBlobs(frame);
        if (!blobs.empty()) {
            lastResults.blobDetected = true;
            lastResults.blobPositions = blobs;
            lastResults.blobX = blobs[0].first;
            lastResults.blobY = blobs[0].second;

            // Calculate angular error
            float fov_h = 62.2f;  // Typical camera FOV
            lastResults.azimuthError = calculateAngularError(
                blobs[0].first, cameraConfig.width, fov_h);
            lastResults.altitudeError = calculateAngularError(
                blobs[0].second, cameraConfig.height, fov_h);
        }
    }

    // Detect ArUco markers
    if (arucoDetector) {
        auto markerIds = arucoDetector->detectMarkers(frame);
        if (!markerIds.empty()) {
            lastResults.arucoDetected = true;
            lastResults.arucoMarkers = arucoDetector->getAllMarkerCentroids();
        }
    }

    // Detect poses
    if (mediaPipeWrapper && mediaPipeWrapper->isInitialized()) {
        int poseCount = mediaPipeWrapper->detectPose(frame);
        if (poseCount > 0) {
            lastResults.poseDetected = true;
            lastResults.poseLandmarks = mediaPipeWrapper->getAllLandmarks(0);
        }
    }

    // Update servo position
    if (lastResults.blobDetected) {
        updateServoPosition(lastResults.azimuthError, lastResults.altitudeError,
                           trackingConfig.trackingUpdateThreshold);
        lastResults.azimuthCommand = servoController->getAzimuth();
        lastResults.altitudeCommand = servoController->getAltitude();
    }

    // Create output visualization
    cv::Mat output = frame.clone();

    // Draw blob visualization
    if (blobTracker) {
        cv::Mat blobVis = blobTracker->getVisualization();
        if (!blobVis.empty()) {
            // Overlay blob visualization
            cv::addWeighted(output, 0.7, blobVis, 0.3, 0, output);
        }
    }

    // Draw ArUco visualization
    if (arucoDetector) {
        cv::Mat arucoVis = arucoDetector->getVisualization();
        if (!arucoVis.empty()) {
            output = arucoVis.clone();
        }
    }

    // Add text overlay with tracking info
    std::string trackInfo = "FPS: " + std::to_string(static_cast<int>(fps));
    if (lastResults.blobDetected) {
        trackInfo += " | Blob: (" + std::to_string(static_cast<int>(lastResults.blobX)) +
                     "," + std::to_string(static_cast<int>(lastResults.blobY)) + ")";
        trackInfo += " | AZ: " + std::to_string(static_cast<int>(lastResults.azimuthCommand)) + "°";
    }

    cv::putText(output, trackInfo, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX,
                0.7, cv::Scalar(0, 255, 0), 2);

    // Log results
    if (lastResults.blobDetected) {
        logResults(lastResults);
    }

    updateFPS();
    return output;
}

FrameProcessor::TrackingResults FrameProcessor::getLastResults() const {
    return lastResults;
}

float FrameProcessor::getFPS() const {
    return fps;
}

float FrameProcessor::calculateAngularError(float pixelCoord, float imageSize, float fov) const {
    // Convert pixel coordinate to angle
    // Center is 0 degrees, edges are ±fov/2
    float normalized = (pixelCoord - imageSize / 2.0f) / imageSize;
    return normalized * fov;
}

void FrameProcessor::updateServoPosition(float xError, float yError, float updateThreshold) {
    if (std::abs(xError) > updateThreshold) {
        float newAz = servoController->getAzimuth() + xError * 0.1f;  // Proportional control
        servoController->setAzimuth(newAz);
    }

    if (std::abs(yError) > updateThreshold) {
        float newAlt = servoController->getAltitude() + yError * 0.1f;
        servoController->setAltitude(newAlt);
    }
}

void FrameProcessor::initializeCSVLogging() {
    if (trackingConfig.csvOutputPath.empty()) {
        return;
    }

    csvFile.open(trackingConfig.csvOutputPath, std::ios::app);
    if (csvFile.is_open()) {
        // Write header if file is new/empty
        csvFile.seekp(0, std::ios::end);
        if (csvFile.tellp() == 0) {
            csvFile << "timestamp,blob_x,blob_y,az_error,alt_error,az_command,alt_command\n";
        }
    }
}

void FrameProcessor::logResults(const TrackingResults& results) {
    if (!csvFile.is_open()) {
        return;
    }

    auto now = std::chrono::system_clock::now();
    auto time_t_val = std::chrono::system_clock::to_time_t(now);

    std::ostringstream row;
    row << time_t_val << ","
        << static_cast<int>(results.blobX) << ","
        << static_cast<int>(results.blobY) << ","
        << std::fixed << std::setprecision(2)
        << results.azimuthError << ","
        << results.altitudeError << ","
        << results.azimuthCommand << ","
        << results.altitudeCommand << "\n";

    csvFile << row.str();
    csvFile.flush();
}

void FrameProcessor::updateFPS() {
    frameCount++;
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - fpsStartTime).count();

    if (elapsed >= 1) {
        fps = frameCount / static_cast<float>(elapsed);
        frameCount = 0;
        fpsStartTime = now;
    }
}
