#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
work=$(mktemp -d)
trap 'rm -f "$work/test" "$work/test.sav" "$work/test.sav.tmp"; rmdir "$work"' EXIT
src=Source/DhakaLife
case "${1:-}" in
    "") test_source=Tests/Native.cpp ;;
    --benchmark) test_source=Tests/Benchmark.cpp ;;
    *) echo "Usage: $0 [--benchmark]" >&2; exit 2 ;;
esac
python3 bake.py
xcrun clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I"$src" "$src"/{City,Navigation,Traffic,Household,Residents,Animation,World,Controls,Interactions,Interiors,Interface,Phone,Weather}.cpp \
    "$test_source" -lz -o "$work/test"
if [[ "$test_source" == Tests/Native.cpp ]]; then
    "$work/test" Content/Runtime/Dhaka.dhk "$work/test.sav"
else
    "$work/test" Content/Runtime/Dhaka.dhk
fi
