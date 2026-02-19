#!/bin/bash

# ChargerController Build Script for Raspberry Pi
# Usage: ./build.sh [clean|debug|release]

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"

# Default build type
BUILD_TYPE="release"

# Parse arguments
if [ "$1" == "clean" ]; then
    echo "Cleaning build directory..."
    rm -rf "${BUILD_DIR}"
    echo "Clean complete."
    exit 0
elif [ "$1" == "debug" ]; then
    BUILD_TYPE="debug"
elif [ "$1" == "release" ]; then
    BUILD_TYPE="release"
fi

echo "========================================"
echo "  ChargerController Build Script"
echo "  Build Type: ${BUILD_TYPE}"
echo "========================================"

# Check for Qt
if ! command -v qmake &> /dev/null; then
    echo "Error: qmake not found. Please install Qt5:"
    echo "  sudo apt-get install qt5-qmake qtbase5-dev"
    exit 1
fi

# Create build directory
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

# Run qmake
echo ""
echo "Running qmake..."
if [ "${BUILD_TYPE}" == "debug" ]; then
    qmake "${PROJECT_DIR}/ChargerController.pro" CONFIG+=debug
else
    qmake "${PROJECT_DIR}/ChargerController.pro" CONFIG+=release
fi

# Build
echo ""
echo "Building..."
make -j$(nproc)

# Check result
if [ -f "${BUILD_DIR}/ChargerController" ]; then
    echo ""
    echo "========================================"
    echo "  Build Successful!"
    echo "  Output: ${BUILD_DIR}/ChargerController"
    echo "========================================"
    echo ""
    echo "To install:"
    echo "  sudo cp ${BUILD_DIR}/ChargerController /usr/local/bin/"
    echo ""
    echo "To run:"
    echo "  ./ChargerController --help"
else
    echo ""
    echo "Build failed!"
    exit 1
fi
