# Sourced from the Unreal directory by both the editor launcher and Mac build.
cast=(SK_Cast_0{0..9} SK_Cast_{10..57})

cast_meshes_current() {
    local asset mesh
    for asset in "${cast[@]}"; do
        mesh="Content/Dhaka/People/$asset.uasset"
        if [[ ! -s "$mesh" || Source/DhakaRig/DhakaRig.cpp -nt "$mesh" ||
              Source/DhakaLife/Cast.h -nt "$mesh" || Source/DhakaLife/Proportions.h -nt "$mesh" ||
              Source/DhakaLife/Swatches.inl -nt "$mesh" || Source/DhakaLife/Palette.h -nt "$mesh" ]]; then
            return 1
        fi
    done
}
