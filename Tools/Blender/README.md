# Dhaka Blender library

Open [Dhaka.blend](Dhaka.blend) in Blender 4.5. The scene displays the two assembled vehicles, the façade modules, tea cart, furniture, shopkeepers and three detail levels of each tree. Use the Outliner to isolate parts. Edit geometry in Edit Mode. The object positions and scales arrange the library for viewing. Exports strip these display transforms.

[The exported GLBs](../../Unreal/Data/Art/Blender) are runtime source files. Blender is only needed to change them. [The Unreal baker](../../Unreal/models.py) converts them to the local coordinates, material attributes and mesh IDs used in Dhaka.dhk. Unreal instances these meshes in the running city. The two vendors also have native skeletal mesh assets.

| Blender meshes | Where to look in Unreal |
| --- | --- |
| Cycle, FrontWheel, RearWheels | Parked and moving close-up rickshaws. Each axle spins independently. |
| CNG, CNGFront, CNGRear | Close-up motor rickshaws. Distant traffic keeps its original single meshes. |
| GalleryBay, SunScreen, BrickScreen | Old Dhaka galleries, Gulshan sun shades and Dhanmondi verandas. These fit onto the existing buildings. |
| ShopBay, TradeSign, ChaCart | Mixed and Old Dhaka shops and pavement tea carts. Tea carts are decorative. |
| TeaTable | Tea houses and restaurants, alongside Poly Haven chairs, cups and teapots. |
| Vendor0, Vendor1 | Shop staff on the pavement and behind café counters, using ABP_Person. |
| Palm0–2, RainTree0–2 | Near, medium and far views of procedural tree sites. The original tree bounds still drive layout. |

## Unreal previews

![Old Dhaka gallery bays and shopfronts](../../docs/blender/District-0-76.jpg)

| Cycle rickshaw | CNG |
| --- | --- |
| ![Floral tail panel and folding hood](../../docs/blender/Traffic-179.jpg) | ![Passenger compartment and driver](../../docs/blender/Traffic-139.jpg) |
| ![Shopkeeper serving tea](../../docs/blender/Character-439.jpg) | ![Table with Poly Haven chairs and cups](../../docs/blender/Character-479.jpg) |

## Export edits

From the repository root, run the following with Blender's Python module. The first two commands set up the optional environment. The export command updates existing GLBs by object name.

```sh
uv venv --python 3.11 build/blender
uv pip install --python build/blender/bin/python bpy==4.5.3 'numpy<2'
build/blender/bin/python Tools/Blender/export.py --from-blend
python3 Unreal/bake.py
```

Keep each mesh name, local origin, vertex colour layer `Paint`, point attribute `_finish` and first UV layer. The game uses finish numbers for materials. Negative U bypasses the atlas. The white print faces receive their Bangla artwork from [Shopfronts.png](../../Unreal/Data/Art/Shopfronts.png) in Unreal. Change the zero-based `print_index` in [streetscape.py](../../Unreal/streetscape.py) to select another of the 16 cells, counted left to right from the bottom. The sign does not change the shop's identity or inventory.

For vendor edits, retain the rest pose, joint names and parenting, four weights per vertex and dye masks. Close the editor and back up any hand-edited vendor assets first. After baking, run the command below to replace just SK_Person_56 and SK_Person_57. It uses the editor module built by `Unreal/build-mac.sh`.

```sh
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
"$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
    "$PWD/Unreal/DhakaLife.uproject" -run=DhakaRig -Vendors -unattended -nop4 -nosound -NullRHI
```

To rebuild everything from the modelling scripts, run `build/blender/bin/python Tools/Blender/export.py` **without** `--from-blend`. This replaces the Blender scene and GLBs, including manual edits. The generator uses [market.py](market.py), the existing transit fittings and axles, and the first two dressed meshes in Studio.gz.

## Check the result

Run `python3 Unreal/Tests/test_bake.py` and `Unreal/test-native.sh` to check the mesh data, skin weights, wheels, levels of detail, atlas selection and city simulation. Use [Play.command](../../Unreal/Play.command) with `-RenderOffscreen -unattended -nosound` and one of the following sets of flags. Images go to Unreal/Saved.

| Flags | Frames |
| --- | --- |
| `-DhakaTrafficSmoke -DhakaTransitSmoke` | Traffic-139, 179, 199 and 219 show both rickshaws |
| `-DhakaDistrictSmoke` | District-0 through District-4 show five neighbourhoods |
| `-DhakaCharacterSmoke` | Character-439 and 459 show café service, 479 shows the table |
