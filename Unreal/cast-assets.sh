# Sourced from the Unreal directory by both the editor launcher and Mac build.
cast=(SK_Cast_0{0..9} SK_Cast_{10..57} SK_Cast_{05,09,10,15,18,21,22,24,29}_Day)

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

# Paint.ush is embedded in each material. Check every output so an
# interrupted editor run cannot leave the street on two different ramps.
paint_materials_current() {
    local material
    for material in Content/Dhaka/M_{Dhaka,Person,Player,Glazing,Cast}.uasset; do
        if [[ ! -s "$material" || Materials.py -nt "$material" ||
              Paint.ush -nt "$material" || SurfacePaint.py -nt "$material" ]]; then
            return 1
        fi
    done
    [[ ! CastShape.ush -nt Content/Dhaka/M_Cast.uasset && ! Cast.ush -nt Content/Dhaka/M_Cast.uasset &&
       ! PlayerSurface.ush -nt Content/Dhaka/M_Player.uasset &&
       ! PlayerShape.ush -nt Content/Dhaka/M_Player.uasset ]]
}

road_material_current() {
    local material=Content/Dhaka/M_Road.uasset
    [[ -s "$material" && -s Content/Dhaka/T_RoadNoise.uasset &&
       ! RoadMaterial.py -nt "$material" && ! Road.ush -nt "$material" && ! Water.ush -nt "$material" ]]
}

exterior_material_current() {
    local material=Content/Dhaka/M_Exterior.uasset
    [[ -s "$material" && -s Content/Dhaka/Canopy.uasset &&
       ! Paint.ush -nt "$material" && ! SurfacePaint.py -nt "$material" &&
       ! Water.ush -nt "$material" && ! Exterior.ush -nt "$material" && ! Exterior.py -nt "$material" &&
       ! Data/Art/Canopy.tga -nt "$material" ]]
}

weather_materials_current() {
    local clouds=Content/Dhaka/M_WeatherClouds.uasset banks=Content/Dhaka/T_CloudBanks.uasset
    [[ -s "$clouds" && -s "$banks" && -s Content/Dhaka/M_WeatherParticles.uasset &&
       ! Sky.ush -nt "$clouds" && ! WeatherMaterials.py -nt "$clouds" && ! CloudBanks.py -nt "$banks" ]]
}
