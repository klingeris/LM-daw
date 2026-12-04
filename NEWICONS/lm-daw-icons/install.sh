#!/bin/sh
# Usage: ./install.sh /path/to/your/lm-daw/repo
set -e
[ -d "$1/cmake/linux/icons" ] || { echo "usage: $0 /path/to/lmms-repo"; exit 1; }
cp -r cmake data "$1"/
echo "Icons replaced in $1"
