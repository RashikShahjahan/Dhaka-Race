#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
game="$PWD/Saved/StagedBuilds/Mac/DhakaLife.app/Contents/MacOS/DhakaLife"
if [[ ! -x "$game" ]]; then
    echo "Run ./build-mac.sh --package from Unreal to build the Mac game first." >&2
    exit 1
fi
# Avoid an intermittent Binned3 memory tracker crash during AppKit startup.
exec "$game" -ansimalloc "$@"
