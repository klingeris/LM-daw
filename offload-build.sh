#!/bin/bash
# Offload build script - runs the build on the client side
#
# Usage: ./offload-build.sh [build options]
#
# This script sends the build request to the client machine,
# where ./build-lm-daw.sh will be executed.
#
# The source directory is synced beforehand so the client has the latest files.

set -euo pipefail

CLIENT="klingeris12@192.168.1.138"
SYNC_DIR="/media/klingeris12/SSD/Projects/LM-daw"
BUILD_SCRIPT="build-lm-daw.sh"

echo "=== Offloading Build ==="
echo "Syncing directory to client..."

# Sync the latest source files to client
rsync -avz --delete "$SYNC_DIR/" "${CLIENT}:$SYNC_DIR/" 2>/dev/null || {
    echo "WARNING: rsync failed - ensure SSH is set up between server and client"
    echo "Trying to run build locally as fallback..."
    ./"$BUILD_SCRIPT" "$@"
    exit 1
}

echo "Running build on client (192.168.1.138)..."
echo "The build script will execute on the remote client machine."

# Run the build on the client via SSH
ssh "$CLIENT" "cd $SYNC_DIR && ./${BUILD_SCRIPT} $*" 2>&1 | tee "$SYNC_DIR/build-client.log"

echo ""
echo "Build complete!"
echo "Log available at: $SYNC_DIR/build-client.log"