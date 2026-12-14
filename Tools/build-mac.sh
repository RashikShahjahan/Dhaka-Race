#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
editor="${UNITY:-/Applications/Unity/Hub/Editor/6000.7.0f1/Unity.app/Contents/MacOS/Unity}"
mkdir -p build
"$editor" -batchmode -quit -projectPath "$PWD" -buildTarget StandaloneOSX \
    -executeMethod LifeBuild.Build -logFile "$PWD/build/unity.log" || {
    tail -60 build/unity.log
    exit 1
}
app="build/Dhaka Life.app"
codesign --force --deep --sign - --timestamp=none "$app"
codesign --verify --deep --strict "$app"
echo "Built and verified $app"
