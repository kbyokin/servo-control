#pragma once

#include <opencv2/core.hpp>
#include <opencv2/aruco.hpp>
#include <vector>
#include <map>

/**
 * ArUco marker detection
 * Detects and tracks ArUco markers in the frame
 */
class ArucoDetector {
public:
    /**
     * Constructor
     * @param dictionaryId ArUco dictionary ID (e.g., cv::aruco::getPredefinedDictionary(cv::aruco::DICT_6X6_250))
     * @param markerSize Marker size in meters (for pose estimation)
     */
    ArucoDetector(int dictionaryId, float markerSize);

    /**
     * Detect ArUco markers in frame
     * @param frame Input frame
     * @return Vector of marker IDs found
     */
    std::vector<int> detectMarkers(const cv::Mat& frame);

    /**
     * Get marker corners
     * @param markerId Marker ID
     * @return Vector of corner points, empty if not found
     */
    std::vector<cv::Point2f> getMarkerCorners(int markerId) const;

    /**
     * Get centroid of marker
     * @param markerId Marker ID
     * @return Centroid position, (-1, -1) if not found
     */
    cv::Point2f getMarkerCentroid(int markerId) const;

    /**
     * Get all detected markers with centroids
     * @return Map of marker ID to centroid
     */
    std::map<int, cv::Point2f> getAllMarkerCentroids() const;

    /**
     * Get frame with detected markers drawn
     * @return Visualization frame
     */
    cv::Mat getVisualization() const;

    /**
     * Estimate pose of marker
     * @param markerId Marker ID
     * @param cameraMatrix Camera intrinsic matrix
     * @param distCoeffs Distortion coefficients
     * @param rvec Output rotation vector
     * @param tvec Output translation vector
     * @return true if pose could be estimated
     */
    bool estimateMarkerPose(int markerId, const cv::Mat& cameraMatrix,
                           const cv::Mat& distCoeffs,
                           cv::Mat& rvec, cv::Mat& tvec) const;

private:
    int dictionaryId;
    float markerSize;
    std::vector<int> detectedIds;
    std::vector<std::vector<cv::Point2f>> detectedCorners;
    std::vector<std::vector<cv::Point2f>> rejectedCandidates;
    cv::Mat lastVisualization;

    // Cache for ArUco detector
    cv::Ptr<cv::aruco::ArucoDetector> detector;

    /**
     * Calculate centroid from corners
     * @param corners Corner points
     * @return Centroid point
     */
    cv::Point2f calculateCentroid(const std::vector<cv::Point2f>& corners) const;
};
