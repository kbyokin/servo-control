#pragma once

#include <opencv2/core.hpp>
#include <vector>
#include <map>
#include <memory>

/**
 * MediaPipe pose detection wrapper
 * Detects human poses using MediaPipe
 */
class MediaPipeWrapper {
public:
    /**
     * Pose landmark indices (from MediaPipe)
     */
    enum class Landmark {
        NOSE = 0,
        LEFT_EYE_INNER = 1,
        LEFT_EYE = 2,
        LEFT_EYE_OUTER = 3,
        RIGHT_EYE_INNER = 4,
        RIGHT_EYE = 5,
        RIGHT_EYE_OUTER = 6,
        LEFT_EAR = 7,
        RIGHT_EAR = 8,
        MOUTH_LEFT = 9,
        MOUTH_RIGHT = 10,
        LEFT_SHOULDER = 11,
        RIGHT_SHOULDER = 12,
        LEFT_ELBOW = 13,
        RIGHT_ELBOW = 14,
        LEFT_WRIST = 15,
        RIGHT_WRIST = 16,
        LEFT_PINKY = 17,
        RIGHT_PINKY = 18,
        LEFT_INDEX = 19,
        RIGHT_INDEX = 20,
        LEFT_THUMB = 21,
        RIGHT_THUMB = 22,
        LEFT_HIP = 23,
        RIGHT_HIP = 24,
        LEFT_KNEE = 25,
        RIGHT_KNEE = 26,
        LEFT_ANKLE = 27,
        RIGHT_ANKLE = 28,
        LEFT_HEEL = 29,
        RIGHT_HEEL = 30,
        LEFT_FOOT_INDEX = 31,
        RIGHT_FOOT_INDEX = 32
    };

    struct PoseLandmark {
        float x;            // X coordinate (normalized 0-1)
        float y;            // Y coordinate (normalized 0-1)
        float z;            // Z coordinate (normalized, relative depth)
        float confidence;   // Confidence score (0-1)
    };

    /**
     * Constructor
     * @param confidenceThreshold Minimum confidence threshold (0-1)
     */
    explicit MediaPipeWrapper(float confidenceThreshold = 0.5f);

    ~MediaPipeWrapper();

    /**
     * Initialize MediaPipe
     * @return true if successful
     */
    bool initialize();

    /**
     * Detect pose in frame
     * @param frame Input BGR frame
     * @return Vector of poses detected (usually 0 or 1)
     */
    int detectPose(const cv::Mat& frame);

    /**
     * Get landmark position
     * @param poseIndex Pose index (usually 0 for single person)
     * @param landmark Landmark type
     * @return Landmark with coordinates (x, y in pixels, z relative depth)
     */
    PoseLandmark getLandmark(int poseIndex, Landmark landmark);

    /**
     * Get all landmarks for a pose
     * @param poseIndex Pose index
     * @return Vector of all landmarks
     */
    std::vector<PoseLandmark> getAllLandmarks(int poseIndex);

    /**
     * Get frame with pose visualization
     * @return Frame with skeleton drawn
     */
    cv::Mat getVisualization() const;

    /**
     * Set confidence threshold
     * @param threshold Threshold value (0-1)
     */
    void setConfidenceThreshold(float threshold);

    /**
     * Check if initialized
     * @return true if initialized
     */
    bool isInitialized() const;

private:
    float confidenceThreshold;
    bool initialized;

    // MediaPipe internal structures
    // These would contain the actual MediaPipe model and detection results
    struct PoseDetectionResult {
        std::vector<PoseLandmark> landmarks;
    };

    std::vector<PoseDetectionResult> lastDetectionResults;
    cv::Mat lastFrame;
    cv::Mat lastVisualization;

    /**
     * Convert normalized coordinates to pixel coordinates
     * @param normX Normalized X (0-1)
     * @param normY Normalized Y (0-1)
     * @param frameWidth Frame width in pixels
     * @param frameHeight Frame height in pixels
     * @return Pixel coordinates
     */
    cv::Point2f normalizedToPixels(float normX, float normY,
                                   int frameWidth, int frameHeight) const;
};
