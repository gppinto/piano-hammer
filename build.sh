#!/bin/bash

echo "======================================"
echo "Piano Hammer - Build Script"
echo "======================================"
echo ""

# Check dependencies
echo "Checking dependencies..."

if ! command -v cmake &> /dev/null; then
    echo "❌ cmake not found"
    exit 1
fi

if ! pkg-config --exists sndfile; then
    echo "❌ libsndfile not found"
    echo "Install: sudo apt-get install libsndfile1-dev"
    exit 1
fi

if ! pkg-config --exists portaudio-2.0; then
    echo "❌ portaudio not found"
    echo "Install: sudo apt-get install portaudio19-dev"
    exit 1
fi

if ! pkg-config --exists aubio; then
    echo "❌ aubio not found"
    echo "Install: sudo apt-get install libaubio-dev"
    exit 1
fi

if ! pkg-config --exists Qt5Core; then
    echo "❌ Qt5 not found"
    echo "Install: sudo apt-get install qt5-default"
    exit 1
fi

if ! pkg-config --exists libavformat; then
    echo "❌ FFmpeg not found"
    echo "Install: sudo apt-get install libavformat-dev libavcodec-dev libswresample-dev libavutil-dev"
    exit 1
fi

echo "✓ All dependencies found!"
echo ""

# Build
echo "Building..."
rm -rf build
mkdir build
cd build

cmake ..
make -j$(nproc)

if [ $? -eq 0 ]; then
    echo ""
    echo "======================================"
    echo "✓ Build successful!"
    echo "======================================"
    echo ""
    echo "To run:"
    echo "  ./build/PianoHammer"
    echo ""
else
    echo ""
    echo "❌ Build failed!"
    exit 1
fi
