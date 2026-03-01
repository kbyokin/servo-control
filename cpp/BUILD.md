# Build and Installation Guide

Complete step-by-step guide for building and installing the C++ servo-control application.

## Quick Start (Raspberry Pi)

```bash
cd cpp
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j4
sudo make install
```

## Detailed Build Instructions

### 1. Prerequisites Installation

#### On Raspberry Pi OS (Debian-based)

```bash
# Update package manager
sudo apt-get update
sudo apt-get upgrade -y

# Install build tools
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config

# Install OpenCV
sudo apt-get install -y \
    libopencv-dev \
    opencv-data

# Install pigpio for servo control
sudo apt-get install -y \
    pigpio \
    libpigpio-dev

# Optional: Install libcamera for native camera support (recommended)
sudo apt-get install -y \
    libcamera-dev \
    libcamera-tools

# Optional: For better performance, install optimization libraries
sudo apt-get install -y \
    libopenmp-dev
```

#### On Ubuntu/Debian Desktop

```bash
# Same as above - all packages are available in standard repositories
sudo apt-get install -y \
    build-essential cmake git pkg-config \
    libopencv-dev opencv-data \
    pigpio libpigpio-dev
```

#### On Fedora/RHEL

```bash
sudo dnf install -y \
    gcc gcc-c++ cmake make git pkg-config \
    opencv-devel \
    pigpio-devel
```

### 2. Verify Dependencies

Check that all required tools are installed:

```bash
# Check CMake version (need >= 3.16)
cmake --version

# Check G++ version (need >= 9)
g++ --version

# Check pkg-config can find OpenCV
pkg-config --modversion opencv4

# Check pigpio is available
pigpio-config 2>/dev/null || echo "pigpio not configured"
```

### 3. Clone or Navigate to Repository

```bash
# If you're setting up fresh:
git clone <repository-url>
cd servo-control/cpp

# Or if already in the directory:
cd cpp
```

### 4. Create Build Directory

```bash
mkdir -p build
cd build
```

### 5. Configure with CMake

#### Option A: Basic Configuration (Recommended for most users)

```bash
cmake -DCMAKE_BUILD_TYPE=Release ..
```

#### Option B: With libcamera Support (Raspberry Pi - Recommended)

```bash
cmake -DCMAKE_BUILD_TYPE=Release \
      -DENABLE_LIBCAMERA=ON ..
```

#### Option C: Optimized for Raspberry Pi 4

```bash
cmake -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_FLAGS="-march=armv7-a -mtune=cortex-a72 -O3" \
      -DENABLE_LIBCAMERA=ON ..
```

#### Option D: With MediaPipe (Advanced)

```bash
# First install MediaPipe framework from source
# Then configure:
cmake -DCMAKE_BUILD_TYPE=Release \
      -DENABLE_MEDIAPIPE=ON \
      -DMEDIAPIPE_INCLUDE_DIR=/path/to/mediapipe/include \
      -DMEDIAPIPE_LIB_DIR=/path/to/mediapipe/lib ..
```

#### Option E: Debug Build (For development)

```bash
cmake -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-g -O0" ..
```

### 6. Build the Project

#### Single-threaded build:
```bash
make
```

#### Multi-threaded build (faster):
```bash
# Use all available CPU cores
make -j$(nproc)

# Or use specific number of threads
make -j4
```

#### Build with verbose output (useful for debugging):
```bash
make VERBOSE=1
```

### 7. Install the Application

#### Option A: System-wide Installation (requires sudo)

```bash
sudo make install
# Binary installed to /usr/local/bin/servo-control-cpp
```

#### Option B: Local Installation (no sudo required)

```bash
# Install to user directory
mkdir -p ~/.local/bin
cp servo-control-cpp ~/.local/bin/
```

#### Option C: Custom Installation Path

```bash
cmake -DCMAKE_INSTALL_PREFIX=/opt/servo-control ..
make
sudo make install
# Binary installed to /opt/servo-control/bin/servo-control-cpp
```

### 8. Verify Installation

```bash
# Check if binary exists and is executable
which servo-control-cpp
servo-control-cpp --help  # If help is implemented

# Run with default config
servo-control-cpp

# Run with custom config
servo-control-cpp ../servo.conf

# Run in background
servo-control-cpp ../servo.conf &

# Check logs
tail -f servo-control.log
```

## Build Troubleshooting

### Issue: CMake not found

```bash
# Install CMake
sudo apt-get install cmake

# Verify minimum version (need 3.16+)
cmake --version
```

### Issue: OpenCV not found

```bash
# Install OpenCV development package
sudo apt-get install libopencv-dev

# Or check if installed:
pkg-config --modversion opencv4
ldconfig -p | grep opencv
```

### Issue: pigpio not found

```bash
# Install pigpio
sudo apt-get install libpigpio-dev

# Start pigpio daemon
sudo pigpiod

# Verify daemon is running
ps aux | grep pigpiod
```

### Issue: Permission denied when accessing GPIO

```bash
# Add user to gpio group
sudo usermod -a -G gpio $USER

# Log out and back in for group membership to take effect
# Or run with sudo temporarily
sudo servo-control-cpp
```

### Issue: Build fails with "C++ standard not supported"

```bash
# Update compiler
sudo apt-get install g++

# Explicitly set C++ standard
cmake -DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_STANDARD_REQUIRED=ON ..
```

### Issue: Out of memory during build (Raspberry Pi)

```bash
# Use fewer threads
make -j2

# Increase swap space
sudo dphys-swapfile swapoff
sudo nano /etc/dphys-swapfile
# Change CONF_SWAPSIZE=2048 to CONF_SWAPSIZE=4096
sudo dphys-swapfile swapon
```

### Issue: pigpio daemon not running

```bash
# Start daemon
sudo pigpiod

# Make it start on boot
sudo systemctl enable pigpiod

# Verify it's running
sudo systemctl status pigpiod
```

## Running the Application

### Direct Execution

```bash
# Run with default settings
servo-control-cpp

# Run with custom config
servo-control-cpp /path/to/servo.conf

# Run with environment variables
SERVO_API_PORT=9000 SERVO_AZ_PIN=18 servo-control-cpp

# Run in background with output redirection
servo-control-cpp &> servo.log &

# Run with nice priority (lower CPU priority)
nice -n 10 servo-control-cpp
```

### As a Systemd Service

Create `/etc/systemd/system/servo-control.service`:

```ini
[Unit]
Description=Servo Control Application
After=network.target pigpiod.service
Wants=pigpiod.service

[Service]
Type=simple
User=pi
Group=pi
WorkingDirectory=/home/pi/servo-control/cpp
ExecStart=/usr/local/bin/servo-control-cpp /home/pi/servo-control/cpp/servo.conf

# Restart policy
Restart=on-failure
RestartSec=10
StartLimitInterval=60s
StartLimitBurst=3

# Resource limits
MemoryLimit=256M
CPUQuota=50%

# Logging
StandardOutput=journal
StandardError=journal
SyslogIdentifier=servo-control

[Install]
WantedBy=multi-user.target
```

Enable and start:

```bash
# Reload systemd daemon
sudo systemctl daemon-reload

# Enable service to start on boot
sudo systemctl enable servo-control

# Start the service
sudo systemctl start servo-control

# Check status
sudo systemctl status servo-control

# View logs
sudo journalctl -u servo-control -f

# Stop the service
sudo systemctl stop servo-control
```

## Development Build

For development with quick iteration:

```bash
cd build

# Configure for debugging
cmake -DCMAKE_BUILD_TYPE=Debug ..

# Build
make -j4

# Run directly from build directory
./servo-control-cpp ../servo.conf

# Edit code, then rebuild
vim ../src/main.cpp
make
./servo-control-cpp ../servo.conf
```

## Clean Build

If you need to rebuild from scratch:

```bash
cd servo-control/cpp
rm -rf build
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j4
sudo make install
```

## Performance Optimization Build

For maximum performance on Raspberry Pi:

```bash
cmake -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_FLAGS="-O3 -march=armv7-a -mtune=cortex-a72 -ffast-math" \
      -DENABLE_LIBCAMERA=ON \
      ..
make -j4
```

## Cross-Compilation (Advanced)

For building on desktop for Raspberry Pi:

```bash
# Install cross-compiler
sudo apt-get install g++-arm-linux-gnueabihf

# Configure for cross-compilation
cmake -DCMAKE_CXX_COMPILER=arm-linux-gnueabihf-g++ \
      -DCMAKE_C_COMPILER=arm-linux-gnueabihf-gcc \
      -DCMAKE_BUILD_TYPE=Release \
      ..
make -j4
```

## Next Steps

1. **Configure the application**: Edit `servo.conf` with your settings
2. **Test servo control**: Use the API endpoints to test servo movement
3. **Tune tracking parameters**: Adjust HSV ranges for your target color
4. **Set up logging**: Enable file logging in the config
5. **Create systemd service**: Follow systemd service instructions for automatic startup

## Support

For issues during build:
1. Check the troubleshooting section above
2. Verify all dependencies are installed
3. Try a clean rebuild
4. Check CMake verbose output: `cmake --debug-output ..`
5. Check build errors carefully for missing libraries

## References

- [CMake Documentation](https://cmake.org/cmake/help/latest/)
- [OpenCV Install Guide](https://docs.opencv.org/master/d7/d9f/tutorial_linux_install.html)
- [pigpio Installation](http://abyz.me.uk/rpi/pigpio/download.html)
- [Raspberry Pi GPIO](https://www.raspberrypi.com/documentation/computers/gpio.html)
