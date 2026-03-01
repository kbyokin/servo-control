#include "mediapipe_wrapper.h"
#include "logging.h"

MediaPipeWrapper::MediaPipeWrapper(float threshold)
    : confidenceThreshold(threshold), initialized(false) {
}

MediaPipeWrapper::~MediaPipeWrapper() {
}

bool MediaPipeWrapper::initialize() {
    // This is a placeholder implementation
    // Full MediaPipe integration requires:
    // 1. Building MediaPipe from source
    // 2. Creating pose detection model
    // 3. Setting up graph configuration
    // For now, we provide the interface but return false
    LOG_WARNING("MediaPipe wrapper - full implementation requires MediaPipe framework");
    LOG_INFO("To enable MediaPipe: install libmediapipe and configure CMakeLists.txt");
    return false;  // Placeholder - not fully implemented
}

int MediaPipeWrapper::detectPose(const cv::Mat& frame) {
    if (!initialized) {
        return 0;
    }

    // Placeholder implementation
    lastFrame = frame.clone();
    lastDetectionResults.clear();

    return lastDetectionResults.size();
}

MediaPipeWrapper::PoseLandmark MediaPipeWrapper::getLandmark(int poseIndex, Landmark landmark) {
    if (poseIndex >= 0 && poseIndex < static_cast<int>(lastDetectionResults.size())) {
        int idx = static_cast<int>(landmark);
        if (idx >= 0 && idx < static_cast<int>(lastDetectionResults[poseIndex].landmarks.size())) {
            return lastDetectionResults[poseIndex].landmarks[idx];
        }
    }
    return PoseLandmark{0, 0, 0, 0};
}

std::vector<MediaPipeWrapper::PoseLandmark> MediaPipeWrapper::getAllLandmarks(int poseIndex) {
    if (poseIndex >= 0 && poseIndex < static_cast<int>(lastDetectionResults.size())) {
        return lastDetectionResults[poseIndex].landmarks;
    }
    return {};
}

cv::Mat MediaPipeWrapper::getVisualization() const {
    return lastVisualization;
}

void MediaPipeWrapper::setConfidenceThreshold(float threshold) {
    confidenceThreshold = threshold;
}

bool MediaPipeWrapper::isInitialized() const {
    return initialized;
}

cv::Point2f MediaPipeWrapper::normalizedToPixels(float normX, float normY,
                                                  int frameWidth, int frameHeight) const {
    return cv::Point2f(normX * frameWidth, normY * frameHeight);
}
