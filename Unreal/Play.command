#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
editor="$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
if [[ ! -x "$editor" ]]; then
    echo "Set UE_ROOT to the installed Unreal 5.9 directory." >&2
    exit 1
fi
source ./cast-assets.sh
if ! cast_meshes_current ||
   [[ ! -f Binaries/Mac/libUnrealEditor-DhakaLife.dylib || ! -f Binaries/Mac/libUnrealEditor-DhakaRig.dylib ||
      ! -f Content/Dhaka/People/ABP_Person.uasset || ! -f Content/Dhaka/M_WeatherParticles.uasset ||
      ! -s Content/Dhaka/M_Cast.uasset || Cast.ush -nt Content/Dhaka/M_Cast.uasset ||
      ! -f Content/Dhaka/M_WeatherClouds.uasset ]]; then
    ./build-mac.sh
else
    python3 prepare.py
fi
# Keep the original 1440 x 900 point window at 2x. Unreal fits smaller displays.
size="2880x1800"
for arg in "$@"; do
    case "$arg" in
        -[Rr]es[XxYy]=*) size=""; break ;;
        -[Rr]ender[Oo]ff[Ss]creen) size="1440x900" ;;
    esac
done
if [[ -n "$size" ]]; then
    set -- "$@" "-ResX=${size%x*}" "-ResY=${size#*x}"
fi
exec "$editor" "$PWD/DhakaLife.uproject" -game -windowed -NoSplash "$@"

