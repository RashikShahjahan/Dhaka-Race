# Dhaka Life for Unreal Engine 5.9

This Mac project runs the game in the DhakaLife C++ module. UnrealBuildTool uses its own C# build rules. The running game has no managed gameplay assembly, .NET host or Python dependency.

## Play on Mac

After packaging, open `Saved/StagedBuilds/Mac/DhakaLife.app` to run the standalone game. Open [Play.command](Play.command) to run the project in game mode through Unreal Editor. The script selects Xcode for this process. It builds on first use. After changing source files, run `./build-mac.sh` from this directory to rebuild. Open [DhakaLife.uproject](DhakaLife.uproject) in Unreal Editor and press Play to work in the editor. The Entry level starts empty because the game creates the city at runtime.

- Move with WASD or the arrows. Drag or press Q and E to turn. Scroll to zoom, then double-click a point on the map to return to the street.
- Press M and type a place name. Select a result and choose Explore 3D or plan an outing.
- Press L to inspect residents and their schedules. Find a walker follows the nearest scheduled traveller.
- Press B to open bus lines. Start a route, pick two street stops at least 300 route metres apart and launch the line. Up to six services can share the household wallet.
- Press N to enter or leave the apartment. Tab switches housemates. Press A to plan activities, order food or call a neighbour. F restores the apartment camera. Use Fit to see all the furniture.
- Space pauses. Keys 1, 2 and 3 select speed. Escape closes panels, clears tracking or opens settings.
- Start with `./Play.command -home` to go directly to the apartment.

The native save is `SaveGames/Native.sav` under Unreal's project Saved directory. The game saves every 30 seconds and at normal exit. For editor game mode this is usually `Unreal/Saved/SaveGames/Native.sav`. Packaged games use the platform-specific Saved directory. Saves from earlier versions are not imported.

## Build and test

Install Unreal Engine 5.9, Xcode with the Metal toolchain, Python 3 and FFmpeg. Set `UE_ROOT` if the engine is outside `/Users/Shared/Epic Games/UE_5.9`. From this directory run

```sh
./test-native.sh
./build-mac.sh
./build-mac.sh --package
```

The first command builds a standalone test executable with Apple Clang and uses a temporary save. It exercises data loading, all 201 place spawns, weekly schedules, movement, the map, household routines, outings, bus planning, fare collection and save validation. Its timing covers the C++ simulation and draw list only. It excludes Unreal and Metal.

The second command stages offline data and builds the Mac editor module. [Materials.py](Materials.py) authors the environment and character materials. [RoadMaterial.py](RoadMaterial.py) builds the street material from [Road.ush](Road.ush) and generates the tileable noise lookup if missing. The last command also builds, cooks and stages the Mac Development game under `Saved/StagedBuilds`. It is a local development build without distribution signing or notarization.

Run `./Play.command -DhakaSmoke -RenderOffscreen -unattended -nosound` for a rendering check. This mode uses a separate `DhakaSmoke.sav` for a save and reload check and exits after 545 frames. The screenshots in Saved include Sadarghat in daylight and at night (120 and 420), a divided avenue in Banani (480), a local overhead view of Ramna (540), the apartment, the city map and an indoor resident.

## Implementation

- [City.cpp](Source/DhakaLife/City.cpp) reads the city, manages resident schedules and builds bus paths with A*.
- [Household.cpp](Source/DhakaLife/Household.cpp) manages needs, plans, shared funds, relationships, bus revenue and saves.
- [Controls.cpp](Source/DhakaLife/Controls.cpp) and [World.cpp](Source/DhakaLife/World.cpp) handle camera movement, contacts, the apartment walking grid, nearby scenery, traffic, actors and street geometry.
- Roads use a pair of quads per link. UV0 measures distance across and along the link. UV1 stores half-width and length, with negative signs indicating paving and divided roads respectively. Vertex red and green encode junction setbacks and blue varies the position of street fittings. Crossings, wear and wet patches are procedural visual details. They do not affect routing, collision or the citywide map.
- [Stage.cpp](Source/DhakaLife/Stage.cpp) builds instanced scenery, caches geometry and uploads an animation texture. A vertex shader applies up to four bone influences for each character vertex. The CPU selects the animation frame. The animation uses sampled poses and rest-pose normals.
- [Interface.cpp](Source/DhakaLife/Interface.cpp) defines the controls and overlays. [Hud.cpp](Source/DhakaLife/Hud.cpp) sends input and draws them through Unreal Canvas.
- [DhakaMode.cpp](Source/DhakaLife/DhakaMode.cpp) owns Unreal cameras, atmosphere, time-of-day lighting, audio and the game lifecycle.

[Data/Dhaka.dhk](Data/Dhaka.dhk) is a baked, gzip-compressed snapshot of the existing project's geometry, textures, animation samples, city graph, residents and travel data. It contains no executable code. The loader expects little-endian data. Changes to [source city data](Data/City) or models do not automatically update this snapshot. [prepare.py](prepare.py) stages the snapshot, credits, lettering and converted audio from [Data/Media](Data/Media). Keep [model credits](../MODEL_CREDITS.md) and the [data attribution](../ATTRIBUTION.txt) with distributions.

The native version uses its own HUD, simplified collision and traffic motion, and sampled character animation. It has not been validated on other operating systems.

