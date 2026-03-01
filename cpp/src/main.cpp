#include "config.h"
#include "logging.h"
#include "servo_control.h"
#include "camera_capture.h"
#include "frame_processor.h"
#include "http_server.h"
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <iostream>
#include <signal.h>

// Global variables for signal handling
static bool running = true;

void signalHandler(int signum) {
    LOG_INFO("Received signal " + std::to_string(signum) + ", shutting down...");
    running = false;
}

int main(int argc, char* argv[]) {
    // Initialize logging
    Logger::getInstance().initialize(LogLevel::INFO, "servo-control.log");
    LOG_INFO("=== Servo Control Application Started ===");

    // Load configuration
    Config& config = Config::getInstance();
    if (argc > 1) {
        config.loadFromFile(argv[1]);
        LOG_INFO("Loaded configuration from " + std::string(argv[1]));
    }
    config.loadFromEnvironment();

    // Get configuration
    auto servoConfig = config.getServoConfig();
    auto cameraConfig = config.getCameraConfig();
    auto apiConfig = config.getAPIConfig();

    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    try {
        // Initialize servo controller
        LOG_INFO("Initializing servo controller...");
        auto servoController = std::make_shared<ServoController>(
            servoConfig.azimuthPin, servoConfig.altitudePin,
            servoConfig.minPulseWidth, servoConfig.maxPulseWidth,
            servoConfig.minAngle, servoConfig.maxAngle);

        if (!servoController->initialize()) {
            LOG_ERROR("Failed to initialize servo controller");
            LOG_INFO("Note: If not on Raspberry Pi, servo control will be unavailable");
        }

        // Initialize camera
        LOG_INFO("Initializing camera...");
        auto camera = CameraFactory::createCamera(
            cameraConfig.useLibcamera, std::stoi(cameraConfig.cameraId),
            cameraConfig.width, cameraConfig.height, cameraConfig.fps);

        if (!camera) {
            LOG_ERROR("Failed to initialize camera");
            return 1;
        }

        // Initialize frame processor
        LOG_INFO("Initializing frame processor...");
        FrameProcessor frameProcessor(servoController, config);

        // Initialize HTTP server
        LOG_INFO("Initializing HTTP server...");
        HTTPServer httpServer(apiConfig.port, apiConfig.host);

        // Register API endpoints
        httpServer.registerHandler("/api/servo/az", [&servoController](
            const std::string& path, const std::string& method, const std::string& body) {
            if (method == "POST") {
                try {
                    // Parse angle from body (simple format: {"angle": 45.0})
                    size_t pos = body.find("angle");
                    if (pos != std::string::npos) {
                        float angle = std::stof(body.substr(pos + 8));
                        servoController->setAzimuth(angle);
                        return "{\"status\": \"ok\", \"angle\": " + std::to_string(angle) + "}";
                    }
                } catch (...) {
                    return "{\"status\": \"error\", \"message\": \"Invalid JSON\"}";
                }
            }
            float az = servoController->getAzimuth();
            return "{\"azimuth\": " + std::to_string(az) + "}";
        });

        httpServer.registerHandler("/api/servo/alt", [&servoController](
            const std::string& path, const std::string& method, const std::string& body) {
            if (method == "POST") {
                try {
                    size_t pos = body.find("angle");
                    if (pos != std::string::npos) {
                        float angle = std::stof(body.substr(pos + 8));
                        servoController->setAltitude(angle);
                        return "{\"status\": \"ok\", \"angle\": " + std::to_string(angle) + "}";
                    }
                } catch (...) {
                    return "{\"status\": \"error\", \"message\": \"Invalid JSON\"}";
                }
            }
            float alt = servoController->getAltitude();
            return "{\"altitude\": " + std::to_string(alt) + "}";
        });

        httpServer.registerHandler("/api/status", [&frameProcessor, &servoController](
            const std::string& path, const std::string& method, const std::string& body) {
            auto results = frameProcessor.getLastResults();
            std::string status = "{\"fps\": " + std::to_string(frameProcessor.getFPS()) + ",";
            status += "\"blob_detected\": " + std::string(results.blobDetected ? "true" : "false") + ",";
            status += "\"az\": " + std::to_string(servoController->getAzimuth()) + ",";
            status += "\"alt\": " + std::to_string(servoController->getAltitude()) + "}";
            return status;
        });

        // Start HTTP server
        if (!httpServer.start()) {
            LOG_ERROR("Failed to start HTTP server");
            return 1;
        }

        LOG_INFO("Application started successfully");
        LOG_INFO("HTTP API available at http://" + apiConfig.host + ":" +
                 std::to_string(apiConfig.port));

        // Main processing loop
        cv::Mat frame;
        int frameCount = 0;

        while (running) {
            // Capture frame
            if (!camera->captureFrame(frame)) {
                LOG_WARNING("Failed to capture frame");
                continue;
            }

            // Process frame
            cv::Mat output = frameProcessor.processFrame(frame);

            // Display frame (optional, comment out for headless operation)
            // cv::imshow("Servo Control - Live View", output);
            // if (cv::waitKey(1) == 27) break;  // ESC to exit

            frameCount++;
            if (frameCount % 100 == 0) {
                LOG_DEBUG("Processed " + std::to_string(frameCount) + " frames");
            }
        }

        LOG_INFO("Main loop exited");

        // Cleanup
        httpServer.stop();
        servoController->shutdown();

        LOG_INFO("=== Servo Control Application Stopped ===");

    } catch (const std::exception& e) {
        LOG_CRITICAL("Exception: " + std::string(e.what()));
        return 1;
    }

    return 0;
}
