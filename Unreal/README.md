# Dhaka Life for Unreal Engine 5.9

This Mac project runs the game in the DhakaLife C++ module. UnrealBuildTool uses its own C# build rules. The packaged game has no managed gameplay assembly, .NET host or Python dependency.

## Play on Mac

After packaging, open `Saved/StagedBuilds/Mac/DhakaLife.app` to run the standalone game. Open [Play.command](Play.command) to run the project in game mode through Unreal Editor. The script selects Xcode for this process. It builds on first use. After changing gameplay C++, run `./build-mac.sh` from this directory to rebuild. Open [DhakaLife.uproject](DhakaLife.uproject) in Unreal Editor and press Play to work in the editor. The Entry level starts empty because the game creates the city at runtime.

- Move with WASD or the arrows. Drag or press Q and E to turn. Scroll to zoom, then double-click a point on the map to return to the street.
- Walk up to a storefront, resident, parked rickshaw or boarding bus at street zoom. Tap E or click the prompt to interact. Click an action to confirm. Escape closes the menu.
- Press I for the shared bag. Tab changes who uses an item. Both controls also work at home.
- Press M and type a place name. Select a result and choose Explore 3D or plan an outing.
- Press L to inspect residents and their schedules. Find a walker follows the nearest scheduled traveller.
- Press B to open bus lines. Start a route, pick two street stops at least 300 route metres apart and launch the line. Up to six services can share the household wallet.
- Press N to enter or leave the apartment. Tab switches housemates. Press A to plan activities, order food or call a neighbour. F restores the apartment camera. Use Fit to see all the furniture.
- Space pauses. Keys 1, 2 and 3 select speed. Escape closes panels, clears tracking or opens settings.
- Start with `./Play.command -home` to go directly to the apartment.

### Rendering performance and 3D resolution

Press Escape to open Settings. **Full effects** is the default. **Performance** shortens the shadow distance, uses two shadow cascades, and skips ambient occlusion, bloom, screen-space reflections and the mirrored river capture. Water still moves. The population, traffic, models, animation and resolution stay the same. The game remembers this choice separately from the household.

Choose a **3D resolution** to adjust the pixel count independently. The game uses Retina pixels for the HUD and menus at every scale. **Auto** adjusts to window size, aiming for about 3.3 million scene pixels between 50% and 100%. For example, a 2880 × 1800 window renders the city at 2304 × 1440 with Auto. Choose **100%** for full detail or a lower percentage for a higher frame rate. The setting takes effect immediately and is saved locally in `GameUserSettings.ini`, independently of the household.

`Play.command` requests a 2880 × 1800 window, equivalent to 1440 × 900 points at 2×. Unreal picks a smaller size when needed. To choose an output size in pixels, use `./Play.command -ResX=2560 -ResY=1600`. Offscreen tests default to 1440 × 900 unless you specify a size.

The native save is `SaveGames/Native.sav` under Unreal's project Saved directory. The game saves every 30 seconds and at normal exit. For editor game mode this is usually `Unreal/Saved/SaveGames/Native.sav`. Packaged games use the platform-specific Saved directory. The game reads DhakaNative1 and DhakaNative2 households and saves in DhakaNative3 format. Indoor visits and daily purchases are matched by site position, model and sign. If a building disappears after a rebake, the player resumes outside. A save during a bus ride resumes on a nearby pavement.

## Street interactions

Start at Sadarghat and walk toward Shital Tea House. When its name appears, tap E or click the prompt to enter. Use WASD or the arrow keys inside. Drag to adjust the view, scroll to zoom and press F to reset it. Walk to the counter and tap E to order milk tea for Tk 20 or pack it for later.

Move next to a café table and tap E to order there. Eating or drinking seats you until you move. In retail shops, approach a display to browse. The counter and displays share that shop’s inventory. Walk back to the entrance mat and press E to leave, or choose **Exit to street** at any time. The game keeps your original street position and camera direction.

[Interiors.cpp](Source/DhakaLife/Interiors.cpp) provides furnished rooms for the 16 street building models. Homes open to shared lobbies, hotels to dining rooms and mills to their packing counters. Outdoor fruit stalls serve you directly. Standalone landmarks and map-only venues have no doorway through this system.

Each shop starts the day with five of each product, or two for apparel, gifts and flowers. At midnight all stock replenishes. A sold-out product stays unavailable at that address until then, including across saves.

The clock pauses while the menu is open. Spending respects money reserved for household plans. Finish pending outings before starting another timed action.

- Most counters open daily from 06:15 through 21:50. The bag holds six purchases. Food and drinks restore needs. Gifts go to the other housemate. Applying a textile consumes it and changes the selected character’s clothing colours.
- At a bank, transfer Tk 100 or 500 between the household wallet and savings. A salon visit improves cleanliness and mood. A free housemate with at least 25 energy can earn Tk 180 for an hour of packing at a mill.
- Introduce yourself to a scheduled walker, view their day or ask for the bearing and straight-line distance to a landmark. Each resident remembers the last day they spoke to each housemate. Background walkers can give directions.
- Parked rickshaws and travel agencies offer up to four nearby destinations. Choosing a fare advances time and moves the player to the destination. Tap E beside a household bus while it boards to ride to the next stop. Escape or walking gets you off early.

[Interactions.cpp](Source/DhakaLife/Interactions.cpp) builds the actions for the current target. [shops.json](Data/City/shops.json) sets sign positions and names. [stock.json](Data/City/stock.json) maps sign names or shop types to up to five [catalog](Data/City/catalog.json) IDs. A sign name takes precedence. Keep item IDs stable across saves.

## Build and test

Install Unreal Engine 5.9, Xcode with the Metal toolchain, Python 3 and FFmpeg. Set `UE_ROOT` if the engine is outside `/Users/Shared/Epic Games/UE_5.9`. From this directory run

```sh
./test-native.sh
./build-mac.sh
./build-mac.sh --package
```

The first command builds a standalone test executable with Apple Clang and uses a temporary save. It exercises data loading, all 201 place spawns, weekly schedules, movement, the map, household routines, outings, bus planning, fare collection and save validation. Its timing covers the C++ simulation and draw list only. It excludes Unreal and Metal.

For a repeatable CPU comparison, run `./test-native.sh --benchmark` with the same city data and compiler before and after a change. It measures the native tick at a fixed simulation step of 1/60 second. It reports mean, 95th and 99th percentile milliseconds for street, map, apartment, all 201 spawns, a crowded block and fast-forward. The checksums cover draw IDs and positions, label counts, traffic distances and sampled resident activity and positions. They exclude transient road tile IDs and are a regression check, not an image comparison.

The second command stages offline data and builds the Mac editor module. [Materials.py](Materials.py) authors the environment and character materials. [RoadMaterial.py](RoadMaterial.py) builds the street material from [Road.ush](Road.ush) and generates the tileable noise lookup if missing. The last command also builds, cooks and stages the Mac Development game under `Saved/StagedBuilds`. It is a local development build without distribution signing or notarization.

Run `./Play.command -DhakaSmoke -RenderOffscreen -unattended -nosound` for a rendering check. This mode uses a separate `DhakaSmoke.sav` for a save and reload check and exits after 1325 frames. The screenshots in Saved include Sadarghat in daylight and at night (120 and 420), a divided avenue in Banani (480), a local overhead view of Ramna (540), the apartment, the city map and an indoor resident. Compare the two lake views (600 and 660) to check ripple motion and shoreline reflections. Frames 720 and 780 show the same busy junction 15 simulated seconds apart. Frames 840 through 1140 cover entering a tea house, walking to the counter, buying tea, checking the bag and leaving. Frames 1200 through 1320 show a market, a textile shop and a bank. Smoke tests use Full effects by default. Add `-DhakaPerformance` to test Performance without changing the saved preference. Compare the same viewport and resolution settings after shader warmup.

## Editing the city

Edit [Data/City](Data/City) and start a new play session. Play.command, Play In Editor, the native test and both Mac build modes check the source files before loading or staging the city. To refresh just the archive, run `python3 bake.py` here. To update a packaged app, run `./build-mac.sh --package` again.

[bake.py](bake.py) writes the little-endian, gzip-compressed DHK3 archive to `Content/Runtime/Dhaka.dhk`. The archive and its cache under `Intermediate/Dhaka` are generated locally. SHA-256 checks cover the inputs, baker code and output. Unchanged builds skip conversion. A failed bake stops launch or packaging and preserves the last complete archive.

- [models.py](models.py) reads the street kit and ferry in [Data/City/Models](Data/City/Models), landmark GLBs selected by place style, and six vehicles from `art.bin`. Keep the existing filenames and use triangle meshes with local-space positions, normals, vertex colours and one embedded atlas for textured street models. Apply transforms before export. The extra variants in [scenery](../scenery) are reference assets. Copy a replacement into the corresponding runtime model slot to use it.
- [layout.cpp](layout.cpp) uses the street graph and polygons, building dimensions, district styles and density grid to rebuild terrain, map pixels, scenery, spawn points and resident seating. The baker compiles this helper with Clang. The Python scripts use the standard library.
- The baker reuses `routines.bin` when its inputs match `routines.sha256`. Editing census or density data, district coordinates, road topology or venue routing fields triggers [population generation](../Tools/seed_city.py) in the local cache. A hand-edited `routines.bin` takes priority. Run `python3 ../Tools/seed_city.py` to replace the bundled sample and its signature intentionally.
- [Data/Art](Data/Art) contains artwork recovered from the original export. `Details.gz` adds storefront and rooftop geometry, `Portraits.gz` supplies the two portraits, and `Studio.gz` holds custom meshes, interiors, dressed characters and animation samples. These finished assets are independent of the optional clothing and furniture sources in `art.bin`.

Run `python3 Tests/test_bake.py` to verify source edits, cache hits, failure recovery and native loading in a temporary copy. The native simulation tests and `../Tools/check_data.py` also check reference counts or checksums for the bundled city. Intentional data changes can change those expectations.

### World generation

[world.json](Data/City/world.json) controls all 150 districts. Run `python3 bake.py` from this directory after edits. The [district report](Intermediate/Dhaka/districts.json) lists each district’s profile, available lots, enabled sites and SHA-256 of its generated site records. Each generated lot belongs to the nearest district anchor in map coordinates. These boundaries approximate neighbourhoods.

The shared layout reserves land around landmarks, samples street frontages and vegetation, then checks spawns against the occupied parcels. The original DHK1 styles keep the placement sequence stable. [world.py](world.py) chooses the visible buildings, height variation, trees and street furniture separately. A lot’s position, orientation and category determine its ID. The district name and unsigned 32-bit `seed` determine its random choices. Changing the seed rerolls the appearance and retention choices across the city while preserving the road graph, lots, household locations and routes.

Edit a profile to change every district that uses it. Districts inherit their profile from `places.json`. To override a profile, set the `districts` object in `world.json` like this.

```json
{
  "Banani": {
    "profile": "luxury",
    "buildings": ["luxury_0", "luxury_1", "office_1"],
    "height": [0.95, 1.2],
    "palms": 0.4,
    "keep": {"trees": 0.8, "wires": 0.5}
  }
}
```

- Choose building names from the first 16 entries of `STREET` in [models.py](models.py). Repeating a name increases its weight. Heights multiply the model’s original height and must be between 0.5 and 2.
- `palms` is the probability of a palm at a tree site. `keep` gives the fraction of eligible lots to retain on average, from 0 to 1. The groups are `buildings`, `trees`, `stalls`, `lamps`, `rickshaws` and `wires`. Missing groups inherit the profile value or default to 1. The rules can thin existing sites without placing new obstacles.
- Changes to one district regenerate its site records and reuse the other districts, meshes and base layout. The baker repacks the single game archive. Changing roads, terrain, anchor positions or density can affect the shared layout and invalidate lot IDs. Keep place and street node order stable for existing saves.

### Lot editor

Run `python3 bake.py --inspect "Banani 11"` and open [editor.html](Intermediate/Dhaka/editor.html) locally. Select the stall in **Find placed object** to see the bundled placement. You can substitute any district name from `places.json`. Drag to pan, scroll to zoom and select a lot. You can hide or restore it, choose another model in the same category or set a building height multiplier. The map shows footprints and override outlines. The game renders the selected models and heights after baking.

Choose **Download world.json** and review the changes before replacing `Data/City/world.json`. The download contains the whole configuration as of export. Re-export before each editing session to include intervening changes. Each inspection replaces the generated editor and [base lot inventory](Intermediate/Dhaka/lots.csv) and leaves the game archive untouched.

For direct edits, add a `lots` object to a district. Use the exact hexadecimal lot ID as the key and an object such as `{"model": "office_0", "height": 1.1}` or `{"enabled": false}` as the value. A pinned lot is enabled by default, even if a retention rule would hide it. Remove the key to restore procedural choices. If a layout change invalidates an ID, remove it or use the new inventory to select a replacement. Invalid edits stop the bake and leave the last working archive in place.

### Free-form placements

In the [lot editor](#lot-editor), pick one of the 22 street models and press **Place**. Move the pointer to preview the footprint and click anywhere on the map to place it. **Esc** cancels placement. Drag a placed object to move it, or select it from **Find placed object** and enter exact coordinates. You can change its model, rotate it, resize it, duplicate it or delete it. The short line indicates the yaw direction. Switching models restores the new model’s default dimensions.

Blue outlines mark manual objects. Red dots mark player spawns. The editor and baker reject buildings, stalls or parked rickshaws covering a spawn. The editor warns when the center falls on a displayed road or enabled lot, or is closer to a different district. Check the whole footprint yourself. Objects can overlap scenery or water, and traffic keeps its original routes. The map shows the selected district’s objects only. A placement belongs to the district in which you created it, even across a boundary.

Use **Download world.json** as described above or add a `placements` array inside a district in `world.json`. For example, a district entry can contain the following objects.

```json
{
  "placements": [
    {"model": "stall", "x": 784.5, "z": 1045, "yaw": 90},
    {"model": "tree", "x": 797, "z": 1045, "width": 12, "depth": 12, "height": 24}
  ]
}
```

Only `model`, `x` and `z` are required. Coordinates and dimensions use map metres. Positive X goes right and positive Z goes down. Yaw defaults to 0 and turns clockwise from up. Width and depth range from 0.1 to 100 metres and height from 0.1 to 250. Parked rickshaws have fixed dimensions. Overhead wires allow depth changes only. The seed, automatic thinning and generated lot IDs have no effect on placed objects. Run `python3 bake.py` to apply changes. Repackage to update a standalone app.

## Citywide rendering

Run `./build-mac.sh` after editing a shader. [Exterior.py](Exterior.py) builds `M_Exterior` from [Exterior.ush](Exterior.ush) after the road material has generated its shared noise texture. Street model IDs select building, foliage, stall and lamp finishes. The terrain uses the baked land-cover colours to distinguish soil, park and river. The city map, interiors, characters and roads keep their own shading paths.

[facades.py](facades.py) adds fittings to matching stock storefronts before detail reduction. Its vertex alpha codes 71–74 select steel, cement, ventilation grilles and brass. The exterior shader adds rain streaks, plaster wear, brickwork and glass highlights. Custom shells without the expected storefront corners skip the fittings.

At city map scale (zoom above 28), the HUD covers the entire viewport, so the game skips Unreal's 3D view while keeping the simulation and controls active. Street views keep up to 150 recent road tiles, plus any extra tiles visible in the current frame. Only inactive tiles can be evicted.

In perspective views with Full effects, [Stage.cpp](Source/DhakaLife/Stage.cpp) captures a mirrored view when the projected terrain samples contain enough nearby water. The capture is 512 pixels wide, omits the terrain itself and disables secondary reflections and dynamic shadows. Animated wave slopes distort that view and change the surface normal. Pausing the simulation stops the waves. Overhead views skip the capture.

[models.py](models.py) creates up to two smaller meshes for each street model. It removes small disconnected parts as units, preserves the original vertex attributes and skips levels that save less than 5% of triangles. The extra IDs are 701–720 and 801–820. [World.cpp](Source/DhakaLife/World.cpp) selects a level by the projected footprint, with separate thresholds for approaching and receding. All levels use the full model's atlas, pivot and transform.

`./test-native.sh` compares the submitted street scenery triangle count with full detail across all 201 spawns at 1280 × 720. The smoke test logs mean elapsed time over the 30 frames before each screenshot. This includes engine and presentation overhead and can vary with shader compilation and frame caps.

## Citywide traffic

Use **B → Follow bus** on an active line to see speed, waiting and boarding status. Cars, vans, CNGs and rickshaws follow the left-hand lanes. Drivers slow for turns, queues and pedestrians, and can pass a slower rickshaw on a wide, undivided approach with clearance. At unsignalled junctions the first movement gets priority based on waiting time, approach width and proximity. Vehicles making the same turn can follow one another through.

[Traffic.cpp](Source/DhakaLife/Traffic.cpp) assigns each link the nearest district’s half-hour congestion profile. It infers signal locations and phases from road widths and approach angles. The bundled map does not provide surveyed traffic lights or live traffic. Every controlled approach needs room for a signal on the pavement. Where a post cannot fit, the junction uses yield rules. Opposing major approaches share a 40-second cycle with amber and all-red intervals. Resident crossing checks, vehicle decisions and rendered lights read the same phase.

Up to 160 nearby drivers retain their position and speed, including behind the camera. Distant ambient traffic uses clock-based route positions until it enters the active area. Buses continue to simulate on the map and indoors, including stops, signals and fares. Household saves retain bus distance and earnings. Local queues, velocities and stop timers are transient.

## Resident behaviour

Press **L** and choose **Find a walker**. The follow view and resident panel show what the person is doing now. The day schedule still shows the planned trip. At normal speed you can see walkers pause at a kerb, wait for signals and passing traffic, then cross. Nearby residents from the same family or district can stop for a chat. Walk towards an oncoming resident to get a greeting. During shop hours, people on shopping trips or visits can look at displays or speak to a shopkeeper. These exchanges use gestures and leave the household wallet unchanged.

[Residents.cpp](Source/DhakaLife/Residents.cpp) runs a native C++ priority selector for scheduled walkers near the street camera. A crossing takes priority over conversation, greetings and shopping. Young children stay with the adult whose trip they share. Timers use game time, with short stops limited by the remaining trip time. The resident catches up along the same route. A large time jump, the city map, entering the apartment or loading a save returns the simulation to scheduled positions. Brief encounters are temporary. Background extras have no daily schedules.

## Character animation

Run `./Play.command -DhakaMotion -RenderOffscreen -unattended -nosound` to capture 240 frames in `Saved/Motion` at a fixed simulation step of 1/30 second. The player walks, turns and stops, then a housemate walks to the sofa, sits and reads. This uses the smoke-test save. To view the sequence, run `ffmpeg -framerate 30 -i Saved/Motion/Frame-%03d.png -pix_fmt yuv420p Saved/Motion.mp4`.

Open `Content/Dhaka/People/ABP_Person` in the Animation Blueprint editor. The player, household, pedestrians, residents and riders use the same 17-bone `SKEL_Person` skeleton across 56 skeletal meshes. Edit the sequence evaluators and the blend times in the AnimGraph. The input order matches `Dhaka::Clip` in [Life.h](Source/DhakaLife/Life.h).

| Action index | Sequence | Time input |
| --- | --- | --- |
| 0 | Idle | ActivityTime |
| 1 | Walk | StrideTime |
| 2–8 | Sleep, Sit, Desk, Reach, Read, Talk, StandTalk | ActivityTime |
| 9 | Pedal | StrideTime |
| 10–13 | Wave, CheckRoad, Browse, Order | ActivityTime from the start of the interaction |

Residents wave when greeted, scan both directions at a crossing, lean towards shop displays and reach towards shopkeepers. The smoke test samples the four clips through the Blueprint and logs hand positions and head movement under `Dhaka gestures`.

[Animation.cpp](Source/DhakaLife/Animation.cpp) tracks phase, facing and position per character. ActivityTime runs over a six-second loop. StrideTime runs over a one-second loop driven by distance travelled, capped at 2.4 cycles per second during fast travel. [People.cpp](Source/DhakaLife/People.cpp) supplies these inputs to each visible character’s Blueprint and reuses skeletal mesh components as people leave view. The book follows the evaluated hand bones.

**Dhaka Terrain Foot IK** runs after blending. [People.cpp](Source/DhakaLife/People.cpp) traces each ankle against surfaces that block Visibility. It uses the street triangles under each foot as a fallback outdoors and the local floor for interiors. New steps and ramps need collision that blocks Visibility. Traces reach 26 cm above and below the base at full character scale. [DhakaAnim.cpp](Source/DhakaLife/DhakaAnim.cpp) adjusts the pelvis, solves both legs and tilts planted feet to the surface normals. Sleeping and pedalling bypass the solver. Select the node to tune Strength and Ankle Height. Both smoke and motion modes log `Dhaka ABP test` with the ankle heights on a tilted step, surface alignment and stride displacement.

The [DhakaRig commandlet](Source/DhakaRig/DhakaRig.cpp) builds the meshes, sequences and Blueprint from the Studio data in the city archive. [Studio.h](Source/DhakaRig/Studio.h) contains the offline pose sampler. To regenerate the assets, close the editor, move the entire `Content/Dhaka/People` directory outside `Content` as a backup and run `./build-mac.sh`. A normal build preserves edited assets and reports missing files in a partial set. Regeneration creates a fresh graph, so keep any custom edits you want to reapply.

## Implementation

- [City.cpp](Source/DhakaLife/City.cpp) reads the city, manages resident schedules and builds bus paths with A*.
- [Household.cpp](Source/DhakaLife/Household.cpp) manages needs, plans, shared funds, relationships, bus revenue and saves.
- [Controls.cpp](Source/DhakaLife/Controls.cpp) and [World.cpp](Source/DhakaLife/World.cpp) handle camera movement, contacts, the apartment walking grid, nearby scenery, traffic, actors and street geometry.
- [Navigation.cpp](Source/DhakaLife/Navigation.cpp) builds the road mesh, directional lane paths, sidewalks and collision triangles from the same street profiles. Each street has one mesh owner even where it spans several blocks. Active road meshes respond to Unreal visibility traces. The native walker uses the same triangle outlines to stay on the bridge deck over water.
- The source graph is two-way. The game infers one lane per direction with left-hand travel and rounds vehicle turns between links. It has no authoritative one-way or turn restrictions. Bus timing, fares and saves still use the original centreline distance. Double-clicking the map projects the player onto an unobstructed sidewalk.
- [Road.ush](Road.ush) uses signed width and length in UV1 to distinguish paving and divided streets. Vertex red and green encode junction setbacks in hundredths of a world unit. Pedestrian routes cross intervening arms at the setback plus 0.25, clipped on short links. Only sufficiently long, wide approaches get zebra paint.
- [Stage.cpp](Source/DhakaLife/Stage.cpp) builds instanced scenery, caches geometry and submits characters to Unreal’s skeletal mesh renderer. The `M_Person` material uses vertex colours and two cloth dye masks in UV0.
- [Interface.cpp](Source/DhakaLife/Interface.cpp) defines the controls and overlays. [Hud.cpp](Source/DhakaLife/Hud.cpp) sends input and draws them through Unreal Canvas.
- [DhakaMode.cpp](Source/DhakaLife/DhakaMode.cpp) owns Unreal cameras, atmosphere, time-of-day lighting, audio and the game lifecycle.

[prepare.py](prepare.py) runs the baker and stages credits, lettering and converted audio from [Data/Media](Data/Media). Keep [model credits](../MODEL_CREDITS.md) and the [data attribution](../ATTRIBUTION.txt) with distributions.

The native version uses its own HUD, kinematic vehicle motion, simplified collision and Unreal Animation Blueprints. It has been tested on macOS only.

