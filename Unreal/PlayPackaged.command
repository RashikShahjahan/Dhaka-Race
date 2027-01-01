#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
stage="${DHAKA_MAC_STAGE:-$PWD/Saved/StagedBuilds/Mac}"
game="$stage/DhakaLife.app/Contents/MacOS/DhakaLife"
if [[ ! -x "$game" ]]; then
    echo "Run ./build-mac.sh --package from Unreal to build the Mac game first." >&2
    exit 1
fi
# An uncached pipeline can hide the first outfit while Metal compiles.
# Allow that frame to wait in the wardrobe preview only. Keep the normal
# proxy policy for live play and for the timed Road 5 route.
for arg in "$@"; do
    if [[ "$arg" == "-DhakaPortraits" || "$arg" == "-DhakaLineup" || "$arg" == "-DhakaG27" || "$arg" == "-DhakaG26" || "$arg" == "-DhakaFitting" ]]; then
        set -- "$@" '-ini:Engine:[SystemSettings]:r.PSOPrecache.ProxyCreationStrategy=0'
        break
    fi
done
# Bypass Binned3. Unreal's memory tracker can still fail during AppKit startup.
exec "$game" -ansimalloc "$@"
