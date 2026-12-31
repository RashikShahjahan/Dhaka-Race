# Dhaka Blender library

## Modular buildings

Open [Buildings.blend](Buildings.blend) in Blender 4.5. The ten collections are example assemblies. Press **F12** to render the overview with the packed shop artwork. In the Outliner, enable the monitor icon for **Modules** to see the 40 source meshes. Each is also marked as a Blender asset. Editing a linked bay in Edit Mode updates all its copies.

![Ten modular buildings rendered in Blender](../../docs/blender/Buildings.jpg)

From left to right, the front row shows Wharf, Gallery, Courtyard, Arcade and Works. The back row shows Frame, Garden, Fin, Commercial and Terrace. The scene illustrates the parts. [Unreal’s building rules](../../Unreal/buildings.py) select and combine them on actual lots.

| Module | Socket and use |
| --- | --- |
| 16 `Base_*` meshes | Centre of the lot at ground level, facing Blender −Y. Each has its original shop ID and atlas coordinates for signs and displays. |
| 10 `*FloorBay` meshes | A 3.75-wide street bay centred on the outer wall. The baker fits three to six across a 15-unit floor. |
| Return, Curtain, Clerestory | Four bays per side or rear elevation. The baker rotates these around the building and adjusts the trim colours. |
| Slab | A floor starts at Z = 0 and the next floor starts at 3.2. The slab covers the exposed terrace when the next storey steps back. |
| 10 `*Roof` meshes | The roof deck sits on the top storey. Allow space for the water tank or exposed columns on compatible roofs. |

Keep the local origins and names. The first UV layer uses U = −2 for geometry visible at all distances, −3 for medium and close views, and −4 for close views. Keep a single code across each untextured triangle. Positive U samples the shop atlas. The point attribute `_finish` selects the surface, including 76 for brick and 78 for glass. Preserve the `Paint` swatches in [FAMILIES](../../Unreal/buildings.py) on faces that should take the alternate palette.

To export edits, use the Blender environment described below and run these commands from the repository root.

```sh
build/blender/bin/python Tools/Blender/buildings_export.py --from-blend
python3 Unreal/bake.py
```

Display transforms and changes to the example layout stay in Blender. Change `course()` in [buildings.py](../../Unreal/buildings.py) to change the repeated bay layout. Run `buildings_export.py` **without** `--from-blend` only to regenerate the scene and overwrite its masters from [architecture.py](architecture.py) and [facades.py](../../Unreal/facades.py). The other library has its own exporter.

### Preview the G4 shopfronts

Run these commands from the repository root after exporting the modules.

```sh
python3 Unreal/bake.py
build/blender/bin/python Tools/Blender/fronts.py
```

[fronts.py](fronts.py) reads the baked models and uses the packed shop artwork from Buildings.blend. It writes [two fixed views](../../docs/art-direction.md#g4-architecture-preview) to `build/g4/street.png` and `build/g4/detail.png`. The scene includes the laundry and tank from [streetscape.py](../../Unreal/streetscape.py). It leaves the source library unchanged. Use the Unreal [Local guide replay](../../Unreal/README.md#build-and-test) to check the additional canopies and lanterns at real addresses.

### Preview a district in Blender

After baking, run the command below with a name from [places.json](../../Unreal/Data/City/places.json). It reads the nearest 24 enabled buildings to that district’s anchor and writes a separate scene to `build/Buildings-Sadarghat.blend`. Use `--count` to adjust the sample size. Each parent stores the map coordinates. The preview uses the exported floor rows, orientation, width, depth, height, setback and roof choices. Pavements, traffic, street overlays and rooftop props are added in Unreal.

```sh
python3 Unreal/bake.py
build/blender/bin/python Tools/Blender/district.py Sadarghat --count 24
```

![Sadarghat generated from baked lots](../../docs/blender/Sadarghat.jpg)

## Pavement and utility kit

[Streets.blend](Streets.blend) contains seven original meshes. The bicycle, fruit cart, bench and planter, noticeboard and bin, and building supplies face Blender −Y. Keep their depths below 1.34 units to fit the pavement. The utility poles use linked copies at the endpoints of a six-unit span. Keep the cable ends at Y ±3. The game scales the span along Y to match the street. The shopfront atlas supplies the Bangla prints at runtime.

The G6 kit uses the city palette on rounded wooden slats, the fruit cart's scalloped umbrella, the enamel bin and the bicycle frame. Keep each prop within its existing bounds. The game uses those bounds to find space on the pavement. [The placement test](../../Unreal/Tests/test_pavement.py) checks the footprint and poster cells after an export.

Use `build/blender/bin/python Tools/Blender/streets.py --from-blend` from the repository root to export mesh edits. Running the script without that flag rebuilds the library from source and replaces its masters.

## Food and tableware

[Food.blend](Food.blend) holds 23 original models. The first row shows egg fried rice, morog polao, beef chui jhal, kacchi, tehari and rezala polao. The remaining rows include breakfast dishes, sweets, drinks, pantry goods and a takeaway box. Look for the flower from the rickshaws on both sides of the cup and teapot.

Keep each origin on the table. The clerk reaches for the cup handle on Blender +Y. On the street, the same saucer sits on the seller’s palm. The takeaway box fits a 25 × 18 cm footprint. Plates fit inside a 36 cm circle, leaving space for the drinks. Use the `Paint` layer and `_finish` values 245 for glazed ceramics, 75 for brass and 255 for matte surfaces.

After editing a mesh in Blender, run these commands from the repository root.

```sh
build/blender/bin/python Tools/Blender/food.py --from-blend
python3 -m unittest Unreal.Tests.test_bake.BakeTest.test_servings Unreal.Tests.test_bake.BakeTest.test_shop_props
python3 Unreal/bake.py
```

Running [food.py](food.py) without `--from-blend` regenerates the library and GLBs from the millimetre dimensions in the script. Keep the order of `SERVINGS` in [models.py](../../Unreal/models.py) aligned with the mesh IDs in [Food.h](../../Unreal/Source/DhakaLife/Food.h). [Food.cpp](../../Unreal/Source/DhakaLife/Food.cpp) matches a catalogue item to its serving by the saved product key.

## Vehicles, street furniture and people

Open [Vehicles.blend](Vehicles.blend) in Blender 4.5 to edit the six cars and vans, motorcycle, six bus liveries, occupants, signal lights and river launch. Road vehicles face Blender +Y. Keep their origins at road level and both axles in body coordinates. The launch faces +X and spans 42 by 10 units at the original waterline. The five linked copies of the first bus’s wheels are for display. Cars and buses share [Transit.png](../../Unreal/Data/Art/Transit.png) for printed details. The bus signs use finishes 16 and 17. After changing lamp positions, update `Scene::drawVehicle` in [World.cpp](../../Unreal/Source/DhakaLife/World.cpp).

Open [Dhaka.blend](Dhaka.blend) for the cycle and motor rickshaws, the façade modules, tea cart, furniture, shopkeepers and three detail levels of each tree. Use the Outliner to isolate parts. Edit geometry in Edit Mode. The object positions and scales arrange the library for viewing. Exports strip these display transforms.

[The exported GLBs](../../Unreal/Data/Art/Blender) are runtime source files. Blender is only needed to change them. [The Unreal baker](../../Unreal/models.py) converts them to the local coordinates, material attributes and mesh IDs used in Dhaka.dhk. Unreal instances these meshes in the running city. The two vendors also have native skeletal mesh assets.

| Blender meshes | Where to look in Unreal |
| --- | --- |
| Cycle, CycleRiver, FrontWheel, RearWheels | Lotus and river panels share the same seat positions and spinning axles. |
| CNG, CNGFront, CNGRear | Motor rickshaws. At a distance the baker groups each vehicle’s three meshes into one. |
| Bus0–5, BusRear, BusFront | Household and ambient buses share the two axle meshes. |
| Taxi, Sedan, Van, SUV, Delivery, Hatchback, Motorcycle | Each body has matching Rear and Front meshes. |
| Driver, Passenger, Rider, BrakeLight, Indicator | Seated occupants and active lamp overlays. |
| Launch | Passenger launch on the Buriganga. Mesh 23 keeps the original river routes. |
| GalleryBay, SunScreen, BrickScreen | Old Dhaka galleries, Gulshan sun shades and Dhanmondi verandas. These dress the first storey of modular buildings. |
| ShopBay, TradeSign, ChaCart | The pavement tea cart uses TradeSign. ShopBay remains in the library as a reference for the [G13 windows](../../Unreal/shopfronts.py). |
| TeaTable, CafeChair | Flowered tables and piped chairs in tea houses and restaurants. |
| Sofa, Settee, TravelBench | Lobby sofa with loose cushions, two-seat bank and salon settee, three-seat travel agency bench. |
| Vendor0, Vendor1 | Shop staff on the pavement and behind café counters, using ABP_Person. |
| Palm, RainTree, Mango, MastTree, Krishnachura, FanPalm, Coconut, Banyan, Mahogany, Bakul | Suffixes 0, 1 and 2 select near, medium and far geometry. The original tree bounds still drive layout. |
| Verge, Petals | Two ground patches with the same grass. The second adds fallen krishnachura blossoms. |

## G7 seating

The five pieces in [furniture.py](furniture.py) share the painted flower from the cycle rickshaw and use the [city swatches](../../Unreal/Source/DhakaLife/Swatches.inl). In Dhaka.blend, keep each pivot at floor level and the front facing Blender −Y. The café chair sits 1.01 m from the table centre. The game scales its 45.5 cm seat height by 1.12 to fit the seated pose. Keep the tabletop at 83 cm and the painted rim outside the two place settings.

Use the [library export](#export-edits) after editing Dhaka.blend directly. To regenerate just these five masters from Python and overwrite their GLBs, run the following commands from the repository root. The test checks floor contact, seat height, table clearance and walking space around the waiting room furniture.

```sh
build/blender/bin/python Tools/Blender/refine.py --furniture
python3 Unreal/Tests/test_furniture.py
python3 Unreal/bake.py
```

The [shop layouts](../../Unreal/Source/DhakaLife/Interiors.cpp) and [apartments](../../Unreal/Source/DhakaLife/Apartment.h) use a shared [C++ kit](../../Unreal/Source/DhakaLife/InteriorKit.h) for fitted furniture, windows, lights and counters.

## Unreal previews

For the [G7 gallery](../../docs/art-direction.md#g7-in-the-game), follow the [packaged interior checks](../../Unreal/README.md#g7-interiors-and-food). Compare the chair backs and dishes from the aisle and the seated camera. Check the teacup again at the street handoff.

[View the G5 fleet in the packaged Mac app](../../docs/art-direction.md#g5-in-the-game)

| Old Dhaka | Sadarghat |
| --- | --- |
| ![Gallery bays and shopfronts](../../docs/blender/District-0-76.jpg) | ![Wharf verandas](../../docs/blender/District-4-76.jpg) |
| **Gulshan** | **Dhanmondi** |
| ![Glazed offices](../../docs/blender/District-1-76.jpg) | ![Garden balconies](../../docs/blender/District-3-76.jpg) |

| Cycle rickshaw | CNG |
| --- | --- |
| ![Floral tail panel and folding hood](../../docs/g5-rickshaw.jpg) | ![Passenger compartment and driver](../../docs/g5-cng.jpg) |
| ![Shopkeeper serving tea](../../docs/blender/Character-439.jpg) | ![Table with Poly Haven chairs and cups](../../docs/blender/Character-479.jpg) |

## Export edits

From the repository root, run the following with Blender's Python module. The first two commands set up the optional environment. Run the export command for the library you edited. Each updates existing GLBs by object name.

```sh
uv venv --python 3.11 build/blender
uv pip install --python build/blender/bin/python bpy==4.5.3 'numpy<2'
build/blender/bin/python Tools/Blender/export.py --vehicles     # Vehicles.blend
build/blender/bin/python Tools/Blender/export.py --from-blend   # Dhaka.blend
python3 Unreal/bake.py
```

Keep each mesh name, local origin, vertex colour layer `Paint`, point attribute `_finish` and first UV layer. The game uses finish numbers for materials. Negative U bypasses the atlas. The white print faces receive their Bangla artwork from [Shopfronts.png](../../Unreal/Data/Art/Shopfronts.png) in Unreal. The 64 cells run left to right in four columns, starting at the bottom. The original 16 prints retain their zero-based `print_index` in [streetscape.py](../../Unreal/streetscape.py). Leave their UVs unchanged in Blender. [The baker](../../Unreal/shopfronts.py) divides the printed V coordinates by four to fit the taller atlas. Cells 16–31 hold counter panels and notices. Cells 32–63 follow [Trades.json](../../Unreal/Data/Art/Trades.json). The sign does not change the shop's identity or inventory.

For vendor edits, retain the rest pose, joint names and parenting, four weights per vertex and dye masks. Close the editor and back up any hand-edited vendor assets first. After baking, run the command below to replace just SK_Person_56 and SK_Person_57. It uses the editor module built by `Unreal/build-mac.sh`.

```sh
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
"$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
    "$PWD/Unreal/DhakaLife.uproject" -run=DhakaRig -Vendors -unattended -nop4 -nosound -NullRHI
```

To recreate Dhaka.blend only, run `build/blender/bin/python Tools/Blender/export.py` **without** `--from-blend`. This replaces that scene and its GLBs, including manual edits. Vehicles.blend is a separate source file. The generator uses [market.py](market.py), [rickshaws.py](rickshaws.py), [furniture.py](furniture.py) and the first two dressed meshes in Studio.gz.

## Check the result

Run `python3 Unreal/Tests/test_bake.py` and `Unreal/test-native.sh` to check the mesh data, skin weights, wheels, levels of detail, atlas selection and city simulation. Use [Play.command](../../Unreal/Play.command) with `-RenderOffscreen -unattended -nosound` and one of the following sets of flags. Images go to Unreal/Saved.

| Flags | Frames |
| --- | --- |
| `-DhakaTrafficSmoke -DhakaTransitSmoke` | Traffic-139 and 159 show the cycle and CNG. Compare the tail paintings at 439 and 539. |
| `-DhakaDistrictSmoke` | District-0 through District-4 show five neighbourhoods |
| `-DhakaCharacterSmoke` | Character-439 and 459 show café service, 479 shows the table |

### Regenerating the shared trees and traffic

Run these commands from the repository root to replace the named meshes in both libraries. Save manual changes first. The scripts keep linked display copies and export the replacement GLBs. To export manual edits, use the library export commands above.

```sh
python3 Tools/Blender/canopy.py
build/blender/bin/python Tools/Blender/refine.py --trees --botany
build/blender/bin/python Tools/Blender/refine.py --fleet --rickshaws
python3 Unreal/bake.py
```

[canopy.py](canopy.py) draws the leaf atlas and places branches and foliage at three distances. Finish 79 uses U from −4 to −3. This maps to the left half of Canopy.tga, with rain trees above and palm leaflets below. [botany.py](botany.py) also uses U from −6 to −5 for four tiles in the right half of the atlas. They hold mango and mast tree leaves, fan palm blades and flower clusters. Bark keeps U = −2.

G23 uses open fans of cutout leaves. Change tier heights, spread and colours in `CROWNS`. Keep the outer corners of every distant spray in both closer meshes. The near mesh folds the centre of the fan and adds fine branchlets. [Exterior.py](../../Unreal/Exterior.py) anchors finish 79 at the bottom of its half-height tile, except for the feather palms where the fronds grow from left to right. Finish 81 marks grass blades in the tree material. Keep fallen flowers below 10 local centimetres to pin them to the ground.

Run `python3 Unreal/Tests/test_canopy.py` to check the shared leaf positions, atlas coordinates, wind anchors and normalized trunk footprints. The [street gallery](../../Unreal/README.md#g6-streets-and-weather) shows all three groups in daylight and monsoon wind.

[fleet.py](fleet.py) fits the six car and van bodies to their existing dimensions. [cabin.py](cabin.py) builds seats, steering wheels, consoles, mirrors, belts and trim. [streetscape.py](../../Unreal/streetscape.py) fits out bus and CNG interiors at bake time. [occupants.py](occupants.py) builds seated figures with eye-level origins and the working lights. [coaches.py](coaches.py) builds buses and the motorcycle. [launch.py](launch.py) builds the double-deck passenger boat.

For transport alone, run the last two commands. `--fleet` replaces 35 masters in Vehicles.blend. `--rickshaws` replaces both painted cycle bodies, the CNG body and four axles in Dhaka.blend. Keep the cycle seats and crank aligned with [Rickshaw.h](../../Unreal/Source/DhakaLife/Rickshaw.h). The bus doors, steps and seats use a common opening centred at local Z 0.22 in game coordinates. Check the result with the [packaged fleet comparison](../../Unreal/README.md#g29-vehicles). Vehicle finish 246 marks silvered mirrors and 247 marks upholstery.
