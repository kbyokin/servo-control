cmake_minimum_required(VERSION 3.16)
project(servo-control-cpp CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# Find required packages
find_package(OpenCV REQUIRED COMPONENTS core imgproc video features2d calib3d)
find_package(pigpio REQUIRED)
find_package(Threads REQUIRED)

# Optional: Find libcamera for Raspberry Pi
find_package(libcamera QUIET)

# Source files
set(SOURCES
    src/main.cpp
    src/config.cpp
    src/logging.cpp
    src/servo_control.cpp
    src/camera_capture.cpp
    src/blob_tracker.cpp
    src/aruco_detector.cpp
    src/mediapipe_wrapper.cpp
    src/http_server.cpp
    src/frame_processor.cpp
)

# Create main executable
add_executable(servo-control-cpp ${SOURCES})

# Link libraries
target_link_libraries(servo-control-cpp
    PRIVATE
    ${OpenCV_LIBS}
    pigpio
    Threads::Threads
)

# Add libcamera support if available
if(libcamera_FOUND)
    target_link_libraries(servo-control-cpp PRIVATE camera)
    target_compile_definitions(servo-control-cpp PRIVATE ENABLE_LIBCAMERA=1)
else()
    message(STATUS "libcamera not found, will use OpenCV camera capture")
endif()

# Include directories
target_include_directories(servo-control-cpp
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)

# Installation
install(TARGETS servo-control-cpp DESTINATION bin)
