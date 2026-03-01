#pragma once

#include <opencv2/core.hpp>
#include <vector>
#include <utility>

/**
 * Blob tracking using HSV color detection
 * Detects colored blobs in HSV color space and returns their positions
 */
class BlobTracker {
public:
    /**
     * Constructor
     * @param hsvLow Lower HSV bound (Scalar with H, S, V)
     * @param hsvHigh Upper HSV bound
     * @param minArea Minimum blob area in pixels
     * @param maxArea Maximum blob area in pixels
     */
    BlobTracker(cv::Scalar hsvLow, cv::Scalar hsvHigh, float minArea, float maxArea);

    /**
     * Detect blobs in frame
     * @param frame Input BGR frame
     * @return Vector of (x, y) positions of detected blobs
     */
    std::vector<std::pair<float, float>> detectBlobs(const cv::Mat& frame);

    /**
     * Detect blobs and get detailed information
     * @param frame Input BGR frame
     * @param centroids Output centroids
     * @param contours Output contours
     * @param areas Output blob areas
     * @return Number of blobs found
     */
    int detectBlobsDetailed(const cv::Mat& frame,
                            std::vector<cv::Point2f>& centroids,
                            std::vector<std::vector<cv::Point>>& contours,
                            std::vector<float>& areas);

    /**
     * Get the last processed frame with blob visualization
     * @return Frame with blobs marked
     */
    cv::Mat getVisualization() const;

    /**
     * Set HSV color range
     * @param low Lower bound
     * @param high Upper bound
     */
    void setHSVRange(cv::Scalar low, cv::Scalar high);

    /**
     * Set blob area constraints
     * @param minArea Minimum area
     * @param maxArea Maximum area
     */
    void setAreaConstraints(float minArea, float maxArea);

private:
    cv::Scalar hsvLow;
    cv::Scalar hsvHigh;
    float minArea;
    float maxArea;
    cv::Mat lastVisualization;

    /**
     * Filter contours by area
     * @param contours Input contours
     * @return Filtered contours
     */
    std::vector<std::vector<cv::Point>> filterContoursByArea(
        const std::vector<std::vector<cv::Point>>& contours);
};
