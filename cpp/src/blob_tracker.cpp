#include "blob_tracker.h"
#include "logging.h"
#include <opencv2/imgproc.hpp>

BlobTracker::BlobTracker(cv::Scalar hsvLow, cv::Scalar hsvHigh, float minArea, float maxArea)
    : hsvLow(hsvLow), hsvHigh(hsvHigh), minArea(minArea), maxArea(maxArea) {
}

std::vector<std::pair<float, float>> BlobTracker::detectBlobs(const cv::Mat& frame) {
    std::vector<cv::Point2f> centroids;
    std::vector<std::vector<cv::Point>> contours;
    std::vector<float> areas;

    detectBlobsDetailed(frame, centroids, contours, areas);

    std::vector<std::pair<float, float>> result;
    for (const auto& centroid : centroids) {
        result.push_back({centroid.x, centroid.y});
    }

    return result;
}

int BlobTracker::detectBlobsDetailed(const cv::Mat& frame,
                                      std::vector<cv::Point2f>& centroids,
                                      std::vector<std::vector<cv::Point>>& contours,
                                      std::vector<float>& areas) {
    centroids.clear();
    contours.clear();
    areas.clear();

    // Convert BGR to HSV
    cv::Mat hsv;
    cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);

    // Create mask for color range
    cv::Mat mask;
    cv::inRange(hsv, hsvLow, hsvHigh, mask);

    // Apply morphological operations to clean up mask
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

    // Find contours
    std::vector<std::vector<cv::Point>> allContours;
    cv::findContours(mask.clone(), allContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // Filter contours by area and calculate centroids
    for (const auto& contour : allContours) {
        double area = cv::contourArea(contour);

        if (area >= minArea && area <= maxArea) {
            cv::Moments m = cv::moments(contour);
            if (m.m00 > 0) {
                float cx = m.m10 / m.m00;
                float cy = m.m01 / m.m00;
                centroids.push_back(cv::Point2f(cx, cy));
                contours.push_back(contour);
                areas.push_back(static_cast<float>(area));
            }
        }
    }

    // Create visualization
    lastVisualization = frame.clone();
    for (size_t i = 0; i < centroids.size(); i++) {
        cv::circle(lastVisualization, centroids[i], 5, cv::Scalar(0, 255, 0), -1);
        cv::drawContours(lastVisualization, contours, i, cv::Scalar(0, 0, 255), 2);
    }

    return centroids.size();
}

cv::Mat BlobTracker::getVisualization() const {
    return lastVisualization;
}

void BlobTracker::setHSVRange(cv::Scalar low, cv::Scalar high) {
    hsvLow = low;
    hsvHigh = high;
}

void BlobTracker::setAreaConstraints(float min, float max) {
    minArea = min;
    maxArea = max;
}
