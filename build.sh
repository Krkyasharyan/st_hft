#!/usr/bin/env bash

set -euo pipefail

# Build script for the solution
echo "Building the solution..."

# Set build directory
BUILD_DIR=src/build

# Check if the source directory exists, if so, delete the existing build directory to ensure a clean build
if [ -d "$BUILD_DIR" ]; then
    echo "Removing existing build directory..."
    rm -rf "$BUILD_DIR"
fi


# Create build directory if it doesn't exist
mkdir -p $BUILD_DIR

cd $BUILD_DIR

# Run cmake to generate build files
# cmake -DCMAKE_BUILD_TYPE=Debug ..
export CC=/usr/bin/clang
export CXX=/usr/bin/clang++
cmake -DCMAKE_BUILD_TYPE=Release ..

make

# Move the generated executable (solution) to the root directory
cp solution ../../

echo "Build completed! The solution binary is ready."

