#pragma once

#include <opencv2/core.hpp>
#include <string>
#include <memory>

/**
 * Abstract camera capture interface
 */
class CameraCapture {
public:
    virtual ~CameraCapture() = default;

    virtual bool initialize() = 0;
    virtual bool captureFrame(cv::Mat& frame) = 0;
    virtual bool setResolution(int width, int height) = 0;
    virtual bool setFPS(int fps) = 0;
    virtual void shutdown() = 0;
    virtual bool isInitialized() const = 0;
};

/**
 * OpenCV-based camera capture
 */
class OpenCVCamera : public CameraCapture {
public:
    /**
     * Constructor
     * @param cameraId Camera device ID (usually 0 for /dev/video0)
     * @param width Capture width
     * @param height Capture height
     * @param fps Frames per second
     */
    OpenCVCamera(int cameraId, int width, int height, int fps);

    ~OpenCVCamera() override;

    bool initialize() override;
    bool captureFrame(cv::Mat& frame) override;
    bool setResolution(int width, int height) override;
    bool setFPS(int fps) override;
    void shutdown() override;
    bool isInitialized() const override;

private:
    int cameraId;
    int width;
    int height;
    int fps;
    cv::VideoCapture capture;
    bool initialized;
};

#ifdef ENABLE_LIBCAMERA

/**
 * libcamera-based capture for Raspberry Pi
 * Provides native camera support with better performance
 */
class LibcameraCapture : public CameraCapture {
public:
    /**
     * Constructor
     * @param cameraId Camera device ID
     * @param width Capture width
     * @param height Capture height
     * @param fps Frames per second
     */
    LibcameraCapture(int cameraId, int width, int height, int fps);

    ~LibcameraCapture() override;

    bool initialize() override;
    bool captureFrame(cv::Mat& frame) override;
    bool setResolution(int width, int height) override;
    bool setFPS(int fps) override;
    void shutdown() override;
    bool isInitialized() const override;

private:
    int cameraId;
    int width;
    int height;
    int fps;
    bool initialized;
    // libcamera internal structures would be defined in implementation
};

#endif

/**
 * Camera factory - creates appropriate camera capture backend
 */
class CameraFactory {
public:
    /**
     * Create camera instance
     * @param preferLibcamera Try to use libcamera first (Pi), fall back to OpenCV
     * @param cameraId Camera device ID
     * @param width Capture width
     * @param height Capture height
     * @param fps Frames per second
     * @return Shared pointer to camera instance
     */
    static std::shared_ptr<CameraCapture> createCamera(
        bool preferLibcamera, int cameraId, int width, int height, int fps);
};
