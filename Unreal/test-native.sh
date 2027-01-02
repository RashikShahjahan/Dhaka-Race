#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
work=$(mktemp -d)
trap 'rm -f "$work/test" "$work/test.sav" "$work/test.sav.tmp" "$work/preview.pcm" "$work/eye"; rmdir "$work"' EXIT
src=Source/DhakaLife
simulation=("$src"/{Simulation,City,Culture,Infrastructure,Streetscape,Skyline,Navigation,Traffic,Commutes,Player,Population,Commerce,Household,Residents,Social,Weather}.cpp)
compiler=(xcrun clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I"$src")
preview=
# Friends and moderation share one test of cross-session enforcement.
if [[ "${1:-}" == "--m12" ]]; then set -- --m10; fi
case "${1:-}" in
    --m3|--m6|--m7|--m8|--m9|--m10|--m11|--m13|--m14|--day)
        python3 bake.py
        include=${PG_INCLUDE:-/opt/homebrew/opt/libpq/include}
        if [[ ! -f "$include/libpq-fe.h" ]]; then include=/Library/PostgreSQL/18/include; fi
        export DHAKA_LIBPQ=${DHAKA_LIBPQ:-"$include/../lib/libpq.5.dylib"}
        if [[ "$1" == "--day" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Daily.cpp)
        elif [[ "$1" == "--m9" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Business.cpp)
        elif [[ "$1" == "--m10" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Community.cpp)
        elif [[ "$1" == "--m11" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Events.cpp)
        elif [[ "$1" == "--m13" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Capacity.cpp)
        elif [[ "$1" == "--m14" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Release.cpp)
        elif [[ "$1" == "--m8" ]]; then
            simulation+=(Tests/Market.cpp)
        elif [[ "$1" == "--m7" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Transit.cpp)
        elif [[ "$1" == "--m6" ]]; then
            simulation+=("$src/Walking.cpp" Tests/Homes.cpp)
        else
            simulation+=(Tests/Online.cpp)
        fi
        "${compiler[@]}" -I"$include" "${simulation[@]}" "$src/OnlineStore.cpp" -lz -o "$work/test"
        python3 "test_${1#--}.py" --native "$work/test"
        exit 0 ;;
    --m2)
        python3 bake.py
        "${compiler[@]}" "${simulation[@]}" Tests/Server.cpp -lz -o "$work/test"
        "$work/test" Content/Runtime/Dhaka.dhk
        exit 0 ;;
    --systems)
        "${compiler[@]}" "${simulation[@]}" Tests/Systems.cpp -lz -o "$work/test"
        "$work/test"
        exit 0 ;;
    ""|--population) test_source=Tests/Native.cpp ;;
    --m5) test_source=Tests/Street.cpp ;;
    --m4) test_source=Tests/Walking.cpp ;;
    --m1) test_source=Tests/SharedCity.cpp ;;
    --traffic) test_source=Tests/Traffic.cpp ;;
    --g1) test_source=Tests/Banasree.cpp ;;
    --g16) test_source=Tests/Skyline.cpp ;;
    --g17) test_source=Tests/StreetLife.cpp ;;
    --g40) test_source=Tests/CastTrace.cpp ;;
    --g43) test_source=Tests/TravelTrace.cpp ;;
    --g44) test_source=Tests/ShopActivity.cpp ;;
    --g58) test_source=Tests/Boundaries.cpp ;;
    --g58-returns) test_source=Tests/Returns.cpp ;;
    --g58-survey) test_source=Tests/BoundarySurvey.cpp ;;
    --g57) test_source=Tests/OuterEast.cpp ;;
    --g56) test_source=Tests/WorkingRiver.cpp ;;
    --g55) test_source=Tests/Northern.cpp ;;
    --g54) test_source=Tests/Southeast.cpp ;;
    --g53) test_source=Tests/Lakeside.cpp ;;
    --g52) test_source=Tests/Central.cpp ;;
    --g51) test_source=Tests/Western.cpp ;;
    --g50) test_source=Tests/Northwest.cpp ;;
    --g49) test_source=Tests/HistoricCore.cpp ;;
    --g48) test_source=Tests/EasternHomes.cpp ;;
    --g10) test_source=Tests/Day.cpp ;;
    --benchmark) test_source=Tests/Benchmark.cpp ;;
    --audio) test_source=Tests/Soundscape.cpp; preview=DhakaSoundscape; python3 soundscape.py ;;
    --g18) test_source=Tests/Atmosphere.cpp; preview=DhakaAtmosphere; python3 soundscape.py ;;
    *) echo "Usage: $0 [--systems|--m1|--m2|--m3|--m4|--m5|--m6|--m7|--m8|--m9|--m10|--m11|--m12|--m13|--m14|--day|--g1|--g10|--g16|--g17|--g18|--g40|--g43|--g44|--g48|--g49|--g50|--g51|--g52|--g53|--g54|--g55|--g56|--g57|--g58|--g58-returns|--g58-survey|--traffic|--benchmark|--audio|--population]" >&2; exit 2 ;;
esac
python3 bake.py
if [[ "$test_source" == Tests/Native.cpp ]]; then python3 lead_models.py; fi
"${compiler[@]}" "${simulation[@]}" \
    "$src"/{Walking,StreetClient,Banasree,Game,CharacterSetup,Persistence,Animation,World,StreetLife,FollowCamera,Controls,Interactions,Interiors,Food,Interface,Phone,Match,Recreation,Soundscape,SoundMix}.cpp \
    "$test_source" -lz -o "$work/test"
if [[ "${1:-}" == "--g40" ]]; then
    for profile in M4 High; do
        for condition in day sunset night rain; do
            printf '%s %s ' "$profile" "$condition"
            "$work/test" Content/Runtime/Dhaka.dhk "$profile" "$condition" | shasum -a 256
        done
    done
elif [[ "${1:-}" == "--g43" ]]; then
    for condition in day sunset night rain; do
        for mode in control waiting; do
            motion=$("$work/test" Content/Runtime/Dhaka.dhk "$condition" "$mode" "$work/eye" | shasum -a 256)
            eye=$(shasum -a 256 < "$work/eye")
            printf '%s %s motion %s eye %s\n' "$condition" "$mode" "${motion%% *}" "${eye%% *}"
            if [[ "$mode" == control ]]; then
                baseline=$motion
            elif [[ "$motion" != "$baseline" ]]; then
                echo "Waiting groups changed travel in $condition" >&2
                exit 1
            fi
        done
    done
elif [[ "${1:-}" == "--population" ]]; then
    "$work/test" Content/Runtime/Dhaka.dhk --population
elif [[ "$test_source" == Tests/Native.cpp || "$test_source" == Tests/Banasree.cpp || "$test_source" == Tests/Day.cpp ]]; then
    "$work/test" Content/Runtime/Dhaka.dhk "$work/test.sav"
elif [[ -n "$preview" ]]; then
    mkdir -p Saved
    "$work/test" Content/Runtime/Dhaka.dhk "$work/preview.pcm"
    ffmpeg -loglevel error -y -f s16le -ar 24000 -ac 2 -i "$work/preview.pcm" "Saved/$preview.wav"
else
    "$work/test" Content/Runtime/Dhaka.dhk
fi
