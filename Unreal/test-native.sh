#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
work=$(mktemp -d)
trap 'rm -f "$work/test" "$work/test.sav" "$work/test.sav.tmp"; rmdir "$work"' EXIT
src=Source/DhakaLife
python3 bake.py
xcrun clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I"$src" "$src"/{City,Navigation,Traffic,Household,Residents,Animation,World,Controls,Interface}.cpp \
    Tests/Native.cpp -lz -o "$work/test"
"$work/test" Content/Runtime/Dhaka.dhk "$work/test.sav"
