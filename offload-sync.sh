#!/bin/bash
# Sync LM-daw project between server and client
#
# Usage: ./offload-sync.sh [direction]
#
# directions: server->client, client->server, or both (default: server->client)

set -euo pipefail

SYNC_DIR="/media/klingeris12/SSD/Projects/LM-daw"
CLIENT="klingeris12@192.168.1.138"

direction="${1:-server->client}"

case "$direction" in
    server->client)
        echo "Syncing from server to client..."
        rsync -avz --delete "$SYNC_DIR/" "${CLIENT}:$SYNC_DIR/"
        echo "Done. Server -> Client"
        ;;
    client->server)
        echo "Syncing from client to server..."
        rsync -avz --delete "${CLIENT}:$SYNC_DIR/" "$SYNC_DIR/"
        echo "Done. Client -> Server"
        ;;
    both)
        echo "Syncing both directions..."
        rsync -avz --delete "$SYNC_DIR/" "${CLIENT}:$SYNC_DIR/"
        rsync -avz --delete "${CLIENT}:$SYNC_DIR/" "$SYNC_DIR/"
        echo "Done. Both sides synced"
        ;;
    *)
        echo "Usage: $0 [server->client|client->server|both]"
        exit 1
        ;;
esac