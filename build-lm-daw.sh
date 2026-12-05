#!/bin/bash
# Build script for LM-daw
#
#   ./build-lm-daw.sh            normal (incremental) build + install
#   CLEAN=1 ./build-lm-daw.sh    wipe the build folder first (use after changing
#                                compiler / generator / installing new -dev packages)
#   BUILD_DIR=/some/path ./build-lm-daw.sh   build somewhere else
#
# Uses ccache (as a compiler *launcher*, not by putting "ccache gcc" in CC/CXX,
# which breaks Qt's autogen step) and Ninja if it is installed.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-$SCRIPT_DIR/build}"

echo "========================================="
echo "LM-daw Build Script"
echo "========================================="
echo "Source directory: $SCRIPT_DIR"
echo "Build directory:  $BUILD_DIR"

# Make sure nothing in the environment forces "ccache gcc" as the compiler
unset CC CXX

if [ "${CLEAN:-0}" = "1" ] && [ -d "$BUILD_DIR" ]; then
    echo "CLEAN=1: removing $BUILD_DIR"
    rm -rf "$BUILD_DIR"
fi
mkdir -p "$BUILD_DIR"

# Pick generator and remember it: CMake refuses to switch generators in an existing build dir
GENERATOR_ARGS=()
if [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
    : # keep whatever generator this build folder already uses
elif command -v ninja >/dev/null 2>&1; then
    GENERATOR_ARGS=(-G Ninja)
    echo "Generator: Ninja"
else
    echo "Generator: Unix Makefiles (install 'ninja-build' for faster builds)"
fi

# ccache as a launcher
LAUNCHER_ARGS=()
if command -v ccache >/dev/null 2>&1; then
    LAUNCHER_ARGS=(-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
    echo "ccache: enabled"
else
    echo "ccache: not installed (sudo apt install ccache)"
fi

# FFTW hints (Debian multiarch layout); harmless if already found
FFTW_ARGS=()
FFTW_LIB="/usr/lib/x86_64-linux-gnu/libfftw3f.so"
if [ -f "$FFTW_LIB" ] && [ -f /usr/include/fftw3.h ]; then
    FFTW_ARGS=(
        -DFFTW_INCLUDE_DIR=/usr/include
        -DFFTW3F_INCLUDE_DIRS=/usr/include
        -DFFTW3F_LIBRARY="$FFTW_LIB"
        -DFFTW3F_LIBRARIES="$FFTW_LIB"
    )
fi

echo ""
echo "Running cmake configuration..."
cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" \
    "${GENERATOR_ARGS[@]}" \
    "${LAUNCHER_ARGS[@]}" \
    "${FFTW_ARGS[@]}" \
    -DPROJECT_DISPLAY_NAME=LM-daw \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_INSTALL_PREFIX="$SCRIPT_DIR/install" \
    -DWITH_LADSPA=ON \
    -DWITH_LV2=ON \
    -DWITH_SDL=ON \
    -DWITH_JACK=ON \
    -DWITH_FLAC=ON \
    -DWITH_VORBIS=ON \
    -DWITH_OGG=ON

echo ""
echo "Building (full log: $BUILD_DIR/build.log)..."
# pipefail makes this stop if the build fails, even though output goes through tee
cmake --build "$BUILD_DIR" -j"$(nproc)" 2>&1 | tee "$BUILD_DIR/build.log"

echo ""
echo "Installing..."
cmake --install "$BUILD_DIR"

echo ""
if command -v ccache >/dev/null 2>&1; then
    echo "ccache statistics:"
    ccache -s | head -12 || true
    echo ""
fi

echo "========================================="
echo "Build complete!"
echo "Source:       $SCRIPT_DIR"
echo "Build:        $BUILD_DIR"
echo "Install:      $SCRIPT_DIR/install"
echo "Run:          $SCRIPT_DIR/install/bin/lmms"
echo "========================================="