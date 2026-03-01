#include "camera_capture.h"
#include "logging.h"
#include <opencv2/videoio.hpp>

// OpenCV Camera Implementation
OpenCVCamera::OpenCVCamera(int cameraId, int width, int height, int fps)
    : cameraId(cameraId), width(width), height(height), fps(fps), initialized(false) {
}

OpenCVCamera::~OpenCVCamera() {
    shutdown();
}

bool OpenCVCamera::initialize() {
    if (initialized) {
        return true;
    }

    capture.open(cameraId);
    if (!capture.isOpened()) {
        LOG_ERROR("Failed to open camera " + std::to_string(cameraId));
        return false;
    }

    // Set camera properties
    capture.set(cv::CAP_PROP_FRAME_WIDTH, width);
    capture.set(cv::CAP_PROP_FRAME_HEIGHT, height);
    capture.set(cv::CAP_PROP_FPS, fps);
    capture.set(cv::CAP_PROP_BUFFERSIZE, 1);  // Minimize buffer for low latency

    LOG_INFO("OpenCV camera initialized: " + std::to_string(width) + "x" +
             std::to_string(height) + " @ " + std::to_string(fps) + " FPS");

    initialized = true;
    return true;
}

bool OpenCVCamera::captureFrame(cv::Mat& frame) {
    if (!initialized || !capture.isOpened()) {
        return false;
    }

    return capture.read(frame);
}

bool OpenCVCamera::setResolution(int w, int h) {
    if (initialized && capture.isOpened()) {
        capture.set(cv::CAP_PROP_FRAME_WIDTH, w);
        capture.set(cv::CAP_PROP_FRAME_HEIGHT, h);
        width = w;
        height = h;
        return true;
    }
    return false;
}

bool OpenCVCamera::setFPS(int f) {
    if (initialized && capture.isOpened()) {
        capture.set(cv::CAP_PROP_FPS, f);
        fps = f;
        return true;
    }
    return false;
}

void OpenCVCamera::shutdown() {
    if (capture.isOpened()) {
        capture.release();
    }
    initialized = false;
}

bool OpenCVCamera::isInitialized() const {
    return initialized;
}

#ifdef ENABLE_LIBCAMERA

// libcamera Camera Implementation
LibcameraCapture::LibcameraCapture(int cameraId, int width, int height, int fps)
    : cameraId(cameraId), width(width), height(height), fps(fps), initialized(false) {
}

LibcameraCapture::~LibcameraCapture() {
    shutdown();
}

bool LibcameraCapture::initialize() {
    // This is a placeholder implementation
    // A real implementation would use libcamera API
    LOG_INFO("libcamera initialization - placeholder (use OpenCV fallback)");
    return false;  // Fall back to OpenCV
}

bool LibcameraCapture::captureFrame(cv::Mat& frame) {
    return false;
}

bool LibcameraCapture::setResolution(int w, int h) {
    width = w;
    height = h;
    return true;
}

bool LibcameraCapture::setFPS(int f) {
    fps = f;
    return true;
}

void LibcameraCapture::shutdown() {
    initialized = false;
}

bool LibcameraCapture::isInitialized() const {
    return initialized;
}

#endif

// Camera Factory Implementation
std::shared_ptr<CameraCapture> CameraFactory::createCamera(
    bool preferLibcamera, int cameraId, int width, int height, int fps) {

#ifdef ENABLE_LIBCAMERA
    if (preferLibcamera) {
        auto camera = std::make_shared<LibcameraCapture>(cameraId, width, height, fps);
        if (camera->initialize()) {
            LOG_INFO("Using libcamera backend");
            return camera;
        }
        LOG_WARNING("libcamera initialization failed, falling back to OpenCV");
    }
#endif

    auto camera = std::make_shared<OpenCVCamera>(cameraId, width, height, fps);
    if (camera->initialize()) {
        LOG_INFO("Using OpenCV camera backend");
        return camera;
    }

    LOG_ERROR("Failed to initialize any camera backend");
    return nullptr;
}
