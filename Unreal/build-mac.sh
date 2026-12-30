#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
project="$PWD/DhakaLife.uproject"
build="$ue/Engine/Build/BatchFiles/Mac/Build.sh"
editor="$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
if [[ ! -x "$editor" || ! -x "$build" ]]; then
    echo "Set UE_ROOT to the installed Unreal 5.9 directory." >&2
    exit 1
fi
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
xcodebuild -version
python3 prepare.py
python3 lead_models.py
"$build" DhakaLifeEditor Mac Development "$project" -WaitMutex -MaxParallelActions=3
road=Content/Dhaka/M_Road.uasset
if [[ ! -f "$road" || ! -f Content/Dhaka/T_RoadNoise.uasset || RoadMaterial.py -nt "$road" || Road.ush -nt "$road" ]]; then
    "$editor" "$project" -run=pythonscript -AllowCommandletRendering -script="$PWD/RoadMaterial.py" -unattended -nop4 -stdout
    test -f "$road" && test -f Content/Dhaka/T_RoadNoise.uasset
fi
source ./cast-assets.sh
if ! paint_materials_current || [[ ! -s Content/Dhaka/T_LeadWoman.uasset || ! -s Content/Dhaka/T_LeadMan.uasset ]]; then
    "$editor" "$project" -run=pythonscript -AllowCommandletRendering -script="$PWD/Materials.py" -unattended -nop4 -stdout
    paint_materials_current
fi
for texture in Woman Man; do
    test -s "Content/Dhaka/T_Lead$texture.uasset"
done
people=Content/Dhaka/People
# Never overwrite a partially edited rig. The commandlet creates a complete set.
if ! compgen -G "$people/*.uasset" >/dev/null; then
    "$editor" "$project" -run=DhakaRig -unattended -nop4 -nosound -stdout -NullRHI
fi
if [[ -s "$people/SKEL_Person.uasset" && ! -e "$people/SK_Person_56.uasset" && ! -e "$people/SK_Person_57.uasset" ]]; then
    "$editor" "$project" -run=DhakaRig -Vendors -unattended -nop4 -nosound -stdout -NullRHI
fi
if [[ ! -e "$people/SK_Lead_00.uasset" && ! -e "$people/SK_Lead_01.uasset" ]]; then
    "$editor" "$project" -run=DhakaRig -Leads -unattended -nop4 -nosound -stdout -NullRHI
fi
# SK_Cast files are generated outputs. Never replace the shared skeleton,
# hand-edited animation graph or earlier wardrobe during a cast rebuild.
if ! cast_meshes_current; then
    "$editor" "$project" -run=DhakaRig -Cast -unattended -nop4 -nosound -stdout -NullRHI
fi
for asset in "${cast[@]}" SK_Lead_0{0,1} SKEL_Person ABP_Person A_{Idle,Walk,Sleep,Sit,Desk,Reach,Read,Talk,StandTalk,Pedal,Wave,CheckRoad,Browse,Order} SK_Person_0{0..9} SK_Person_{10..57}; do
    if [[ ! -s "$people/$asset.uasset" ]]; then
        echo "Missing $asset. Restore it or move $people outside Content and rebuild the entire rig." >&2
        exit 1
    fi
done
if ! exterior_material_current; then
    "$editor" "$project" -run=pythonscript -AllowCommandletRendering -script="$PWD/Exterior.py" -unattended -nop4 -stdout
    exterior_material_current
fi
clouds=Content/Dhaka/M_WeatherClouds.uasset
precipitation=Content/Dhaka/M_WeatherParticles.uasset
if [[ ! -s "$clouds" || ! -s "$precipitation" || WeatherMaterials.py -nt "$clouds" || WeatherMaterials.py -nt "$precipitation" ]]; then
    "$editor" "$project" -run=pythonscript -AllowCommandletRendering -script="$PWD/WeatherMaterials.py" -unattended -nop4 -stdout
    test -s "$clouds" && test -s "$precipitation"
fi
if [[ "${1:-}" == "--package" ]]; then
    "$ue/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$project" -platform=Mac -clientconfig=Development \
        -build -cook -stage -pak -package -NoDebugInfo -nocompileeditor -nop4 -unattended
fi
