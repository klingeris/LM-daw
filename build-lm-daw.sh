#!/bin/bash
# Build script for LM-daw
#
#   ./build-lm-daw.sh            normal (incremental) build + install
#   CLEAN=1 ./build-lm-daw.sh    wipe the build folder first (use after changing
#                                compiler / generator / installing new -dev packages)
#   BUILD_DIR=/some/path ./build-lm-daw.sh   build somewhere else
#   JOBS=2 ./build-lm-daw.sh     limit parallel compile jobs (default: nproc)
#   BUILD_TYPE=Release ./build-lm-daw.sh     build type (default: keep the one
#                                already in the build dir, or RelWithDebInfo)
#   CCACHE_DIR=/some/path ./build-lm-daw.sh  where ccache stores its cache
#                                (default: <repo>/.cache/ccache, i.e. on the
#                                same drive as the source tree)
#
# Uses ccache (as a compiler *launcher*, not by putting "ccache gcc" in CC/CXX,
# which breaks Qt's autogen step) and Ninja if it is installed.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-$SCRIPT_DIR/build}"
JOBS="${JOBS:-$(nproc)}"

# Preserve the build type of an existing build directory unless explicitly
# overridden, so running this script does not silently trigger a full rebuild
# (different build types use different compiler flags and thus different ccache
# entries).
if [ -n "${BUILD_TYPE:-}" ]; then
    : # keep user-provided value
elif [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
    BUILD_TYPE="$(sed -n 's/^CMAKE_BUILD_TYPE:STRING=//p' "$BUILD_DIR/CMakeCache.txt")"
    BUILD_TYPE="${BUILD_TYPE:-RelWithDebInfo}"
else
    BUILD_TYPE="RelWithDebInfo"
fi
# Keep the ccache by default next to the source tree instead of in the home
# directory, so it lives on the same (fast) drive as the project. Override with
# CCACHE_DIR=... if you prefer a different location.
CCACHE_DIR="${CCACHE_DIR:-$SCRIPT_DIR/.cache/ccache}"
CCACHE_MAXSIZE="${CCACHE_MAXSIZE:-10G}"
export CCACHE_DIR CCACHE_MAXSIZE
mkdir -p "$CCACHE_DIR"

echo "========================================="
echo "LM-daw Build Script"
echo "========================================="
echo "Source directory: $SCRIPT_DIR"
echo "Build directory:  $BUILD_DIR"
echo "Parallel jobs:    $JOBS"
echo "Build type:       $BUILD_TYPE"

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
    # keep whatever generator this build folder already uses
    EXISTING_GENERATOR="$(sed -n 's/^CMAKE_GENERATOR:INTERNAL=//p' "$BUILD_DIR/CMakeCache.txt")"
    echo "Generator: ${EXISTING_GENERATOR:-existing} (keeping existing build dir)"
    if [ "$EXISTING_GENERATOR" = "Unix Makefiles" ] && command -v ninja >/dev/null 2>&1; then
        echo "           Ninja is installed; run CLEAN=1 to switch (full rebuild)"
    fi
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
    echo "ccache: enabled ($CCACHE_DIR)"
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
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_INSTALL_PREFIX="$SCRIPT_DIR/install" \
    -DWITH_LADSPA=ON \
    -DWITH_LV2=ON \
    -DWITH_SDL=ON \
    -DWITH_JACK=ON \
    -DWITH_FLAC=ON \
    -DWITH_VORBIS=ON \
    -DWITH_OGG=ON

echo ""
echo "Building (full log: $BUILD_DIR/build.log, jobs: $JOBS)..."
# pipefail makes this stop if the build fails, even though output goes through tee
cmake --build "$BUILD_DIR" --parallel "$JOBS" 2>&1 | tee "$BUILD_DIR/build.log"

echo ""
echo "Installing..."
cmake --install "$BUILD_DIR"

echo ""
if command -v ccache >/dev/null 2>&1; then
    echo "ccache statistics ($CCACHE_DIR):"
    ccache -s | head -12 || true
    echo ""
fi

echo "========================================="
echo "Build complete!"
echo "Source:       $SCRIPT_DIR"
echo "Build:        $BUILD_DIR"
echo "Install:      $SCRIPT_DIR/install"
echo "ccache:       $CCACHE_DIR"
echo "Run:          $SCRIPT_DIR/install/bin/lmms"
echo "========================================="