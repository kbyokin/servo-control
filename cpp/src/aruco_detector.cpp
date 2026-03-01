#include "aruco_detector.h"
#include "logging.h"
#include <opencv2/imgproc.hpp>

ArucoDetector::ArucoDetector(int dictionaryId, float markerSize)
    : dictionaryId(dictionaryId), markerSize(markerSize) {
    try {
        auto dictionary = cv::aruco::getPredefinedDictionary(dictionaryId);
        detector = cv::aruco::ArucoDetector(dictionary);
        LOG_INFO("ArUco detector initialized with dictionary " + std::to_string(dictionaryId));
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize ArUco detector: " + std::string(e.what()));
    }
}

std::vector<int> ArucoDetector::detectMarkers(const cv::Mat& frame) {
    detectedIds.clear();
    detectedCorners.clear();
    rejectedCandidates.clear();

    if (!detector) {
        return detectedIds;
    }

    try {
        detector->detectMarkers(frame, detectedIds, detectedCorners, rejectedCandidates);
        LOG_INFO("Detected " + std::to_string(detectedIds.size()) + " ArUco markers");
    } catch (const std::exception& e) {
        LOG_ERROR("ArUco detection error: " + std::string(e.what()));
    }

    // Create visualization
    lastVisualization = frame.clone();
    if (!detectedIds.empty()) {
        cv::aruco::drawDetectedMarkers(lastVisualization, detectedCorners, detectedIds);
    }

    return detectedIds;
}

std::vector<cv::Point2f> ArucoDetector::getMarkerCorners(int markerId) const {
    for (size_t i = 0; i < detectedIds.size(); i++) {
        if (detectedIds[i] == markerId) {
            return detectedCorners[i];
        }
    }
    return {};
}

cv::Point2f ArucoDetector::getMarkerCentroid(int markerId) const {
    auto corners = getMarkerCorners(markerId);
    if (!corners.empty()) {
        return calculateCentroid(corners);
    }
    return cv::Point2f(-1, -1);
}

std::map<int, cv::Point2f> ArucoDetector::getAllMarkerCentroids() const {
    std::map<int, cv::Point2f> result;
    for (size_t i = 0; i < detectedIds.size(); i++) {
        result[detectedIds[i]] = calculateCentroid(detectedCorners[i]);
    }
    return result;
}

cv::Mat ArucoDetector::getVisualization() const {
    return lastVisualization;
}

bool ArucoDetector::estimateMarkerPose(int markerId, const cv::Mat& cameraMatrix,
                                       const cv::Mat& distCoeffs,
                                       cv::Mat& rvec, cv::Mat& tvec) const {
    auto corners = getMarkerCorners(markerId);
    if (corners.empty()) {
        return false;
    }

    // Prepare 3D points (marker corners in marker coordinate frame)
    float halfSize = markerSize / 2.0f;
    std::vector<cv::Point3f> objPoints = {
        cv::Point3f(-halfSize, halfSize, 0),
        cv::Point3f(halfSize, halfSize, 0),
        cv::Point3f(halfSize, -halfSize, 0),
        cv::Point3f(-halfSize, -halfSize, 0)
    };

    // Solve PnP
    bool success = cv::solvePnP(objPoints, corners, cameraMatrix, distCoeffs, rvec, tvec);

    return success;
}

cv::Point2f ArucoDetector::calculateCentroid(const std::vector<cv::Point2f>& corners) const {
    if (corners.empty()) {
        return cv::Point2f(0, 0);
    }

    cv::Point2f sum(0, 0);
    for (const auto& corner : corners) {
        sum += corner;
    }
    return sum * (1.0f / corners.size());
}
