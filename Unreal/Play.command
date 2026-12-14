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
if [[ ! -f Binaries/Mac/libUnrealEditor-DhakaLife.dylib || ! -f Content/Runtime/Dhaka.dhk ]]; then
    ./build-mac.sh
fi
exec "$editor" "$PWD/DhakaLife.uproject" -game -windowed -ResX=1440 -ResY=900 -NoSplash "$@"

