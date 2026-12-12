# Dhaka Drive

A native Godot 4.7.2 driving game for macOS. Start in a Bengal GT on Ahsanullah Road, follow the Buriganga to Ahsan Manzil, or park and explore on foot. The game runs offline.

![Dhaka Drive in Godot at sunset on the Sadarghat waterfront](docs/sadarghat.png)

## Play

[**Download Dhaka Drive 1.0.0 for macOS**](https://raw.githubusercontent.com/RashikShahjahan/Dhaka-Race/macos-v1.0.0/DhakaDrive-macOS.tar.xz) (79 MB) · [SHA-256 checksum](https://raw.githubusercontent.com/RashikShahjahan/Dhaka-Race/macos-v1.0.0/DhakaDrive-macOS.tar.xz.sha256) · [Release notes](https://github.com/RashikShahjahan/Dhaka-Race/releases/tag/v1.0.0)

Open **DhakaDrive-macOS.tar.xz** in Finder, or run `cd ~/Downloads && tar -xf DhakaDrive-macOS.tar.xz` in Terminal. Move **Dhaka Drive.app** into Applications and launch it. This universal build targets Apple Silicon on macOS 13 or later and Intel Macs on macOS 11 or later with Metal support. The app is ad hoc signed and has no Apple notarization. If macOS asks for verification, check the source and checksum before using Apple's [instructions for opening a trusted app](https://support.apple.com/en-us/102445).

Use **Esc → Settings** to change the weather, sky, quality, steering assistance or active map. The full Dhaka map has 12 missions. Arcade has a smaller hand-built grid and four missions. Progress is stored separately on each map in Godot's user data folder.

| Control | Action |
| --- | --- |
| W A S D or arrow keys | Accelerate, brake, reverse and turn, or walk |
| Space / Shift | Handbrake / sprint on foot |
| E | Exit a stopped vehicle or enter a nearby one |
| F / 1–3 | Start a conversation / choose a reply |
| G / B | Enter or leave a shop / buy the selected item |
| M / T | City map / phone |
| C / left drag | Cycle chase, high, close and hood views / orbit the camera |
| V / F12 | Open Photo Mode / save a photo |
| H / R / Q | Horn / radio / mute |
| Esc or P | Pause, missions, garage, settings and controls |
| F2 / F11 | Hide the HUD / toggle full screen |
| Backspace / F5 | Recover your vehicle / save |

### Exploring Dhaka

* Press **E** when stopped, then **F** near a pedestrian. In a conversation, choose **1**, then **2** to review an available delivery. Choose **1** again to accept. The phone keeps recent conversations and can replay the Bengali audio.
* Open **T → Ride**, choose a destination and request a motorbike, CNG or car. You board immediately. Press **Space** to finish the trip or **E** to get out along the route.
* Use **T → Bag → Nearby shops** to mark an entrance. On foot, use **G** to enter. Browse with arrow keys and use **B** to buy. Open the bag to eat or drink. Hotel bookings give eight hours of rest. Stopped vehicles allow a two-hour nap.
* Use **T → Traffic** to see estimated speeds by time of day. The profiles are local game data. The game makes no network requests.

### Port notes

The native game uses its own saves. Browser save data is not imported. Building placement and interiors are generated from the road network and shop catalog. Passenger pickup, hotel stays and conversations are simplified for this version. Temporary rides, GPS pins and parcel requests end when you quit.

## Graphics

Godot Forward+ renders Sadarghat with atmospheric lighting, street details, and dynamic river reflections. Rain fills puddles, softens the skyline and kicks up spray behind the tires. The Bengal GT responds with visible body roll and weight transfer as you steer and brake. Choose **Esc → Settings → Weather → Auto** for rain that rolls in and clears over the day-night cycle.

High is the default. Ultra adds ambient occlusion, more detailed shadows and higher resolution reflections. Performance reduces the lighting and weather effects. Press **V** on the street to freeze the scene in Photo Mode. Drag to orbit, scroll to zoom and press **F12** to save a PNG to `user://photos`.

![Night rain on Ahsanullah Road, captured in the Godot game](docs/rain.png)

## Build and test

Install Godot 4.7.2 and its matching export templates. Import the root project in the Godot editor and press F5, or use the command line with the Godot executable on PATH.

```sh
godot --headless --import
godot --headless --script tests/navigation.gd
godot --headless --script tests/gameplay.gd
godot --headless --script tests/traffic.gd
godot --audio-driver Dummy --script tests/idle_rendering.gd
mkdir -p build
godot --headless --export-release macOS "$PWD/build/DhakaDrive-macOS.zip"
python3 tests/verify_macos.py build/DhakaDrive-macOS.zip
```

The idle rendering test opens a game window. Keep it visible and leave the controls untouched while it checks that paused screens stop redrawing and camera movement wakes the renderer.

The download branch contains the same signed app, repacked as a smaller tar.xz archive. The verifier checks the Godot export ZIP for archive integrity, the executable bit, the Intel and Apple Silicon slices, code signature page hashes and sealed resources. It cannot test macOS Gatekeeper or launch the app. A Linux preset is also included for runtime testing.

## Credits

Adapted from the supplied Dhaka Drive offline game. Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), available under ODbL 1.0. Built with the [Godot Engine](https://godotengine.org/license/). See [attribution and licenses](ATTRIBUTION.txt) for data sources, typefaces and texture credits.
