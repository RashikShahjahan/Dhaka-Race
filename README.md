# Dhaka Life

Share a flat by the Buriganga with Maya and Rafi. Plan their days, balance a household budget, get to know neighbours and explore Dhaka. This is an offline single-player Unity 6.7 simulation.

![Maya and Rafi at home in Sadarghat](docs/home.png)

## Play

Open the project root in Unity **6000.7.0f1**, open **Assets/Scenes/Sadarghat.unity** and press Play. The scene builds its geometry at runtime. The locally built Mac player is **build/Dhaka Life.app**.

The camera opens close to the housemates. Scroll in to follow the selected person or click their active portrait for a full-body view. **Fit** shows [the whole apartment](docs/flat.png). Press **F** to return to the opening camera distance.

[Character close-up](docs/portrait.png) · [Reading on the sofa](docs/reading.png)

Click the kitchen to cook, the desk to work, or the dining table to share a meal. Click a portrait to switch housemates. Each has a separate queue of four plans. If they want the same furniture, one waits. Shared plans require both people to be free. A new manual plan replaces the current autonomous activity.

| Control | Action |
| --- | --- |
| Tab | Switch housemate |
| A | Activities, food delivery and neighbours |
| M or front door | Explore Dhaka |
| L or City life | Watch residents across Dhaka |
| N or Explore 3D | Open the current neighbourhood or follow the selected resident in 3D |
| Space | Pause or resume |
| 1, 2, 3 | Normal, 3× or 8× speed |
| Scroll / right-drag | Zoom / turn the view |
| Fit / F | Show the whole flat / return to character view |
| Esc | Close a panel or open settings |

Four game minutes pass per second at normal speed. Menus pause the clock, except for **City life** and **Explore 3D**. **Plans** shows remaining time and reservations. **Decor** changes textiles and offers permanent upgrades. Each upgrade adds 12 Fun when using that part of the home.

Both housemates use the same wallet. Plans reserve their costs. Cancelling an outing after an encounter still uses its fee. Up to Tk 250 of available money goes toward expenses at midnight. Cooking at home is free. Design practice and completed commissions increase skill, and higher levels pay more. Exhaustion or severe hunger halves a commission's pay.

## Explore in 3D

Press **M**, search for a neighbourhood, select it and click **Explore 3D**. The view opens near a resident when possible. You can also double-click any point on the live map or scroll in past maximum map zoom. Drag to pan, right-drag to rotate and scroll to zoom. To return to the live map, zoom all the way out or press **L**.

![Following a resident through Kotwali](docs/walker.png)

Click a person to travel with them. **Find a walker** jumps to the closest person on a journey, which can take you outside the area if the streets are quiet. **See day** opens their schedule. Dragging releases the camera. At street speed 1×, eight real seconds pass per simulated minute. Use **Space** to pause, or **8×** and **40×** to move through a shift or a school day faster.

![A classroom in Darus Salam](docs/school.png)

The same 12,614 fictional residents appear in both views. The 3D scene uses the mapped roads, parks and waterways at a compressed scale. Buildings, furniture, entrances and activities are stylized. The simulation assigns home and venue interiors to nearby lots, with short connecting walks at the ends of the mapped routes. Several people using the same street node may share a cutaway. All journeys use a walking animation. The number of people in view varies by place and time of day.

## Watch the city

Press **L** or click **City life**. Each moving dot follows a fictional resident. Select one, choose **Follow** and speed up time to see the trip along mapped streets. **Household** cycles through the people who live at the same home. **Follow in 3D** takes you into the same person’s day at street level. To explore a particular part of Dhaka, choose a destination on the city map and click **City life**.

![The city on a Sunday morning](docs/city-life.png)

Switch to **Home density** to see [the residential estimates](docs/density.png). They stay constant throughout the day. The activity counts on the right change with the simulation. The **nearby** count includes simulated residents away from home within 650 metres of the scene's anchor. A small sample of passersby appears on the footway or in an outing scene. Click a passerby to see their day. Their character models move along local paths in the diorama. The [live map](docs/follow.png) shows their actual simulated route.

### How the population works

* The [Bangladesh Bureau of Statistics 2022 census](https://file.portal.gov.bd/media/a843c98f-964e-4de5-a7a4-f0732be76fa2/uploaded-files/2024-01-31-15-51-b53c55dd692233ae401ba013060b9cbb.pdf) counted 5,990,723 people in Dhaka North and 4,305,063 in Dhaka South. The simulation apportions 10,296 representative residents among the 50 thanas, roughly one per thousand people. Each thana contributes its population once across the 135 associated neighbourhoods. Another 2,318 residents represent the 15 outlying neighbourhoods, estimated separately from the residential grid.
* [WorldPop's constrained Bangladesh 2022 grid](https://hub.worldpop.org/geodata/summary?id=72492) was aggregated in the supplied offline edition into blocks about 425 × 461 metres. Each block's mass is split among eligible street nodes before sampling homes. The association of nodes with their closest neighbourhood anchor approximates geographic boundaries. This grid models where people live. It cannot measure pedestrian traffic.
* The 12,614 residents share 3,637 synthetic households. Age sampling combines regional decade totals and local under-ten proportions. Names, family groups, ages within bands, employment, opening hours and daily choices are fictional. An assignment to a mapped venue says nothing about its actual patrons or employees.
* Each resident has two precomputed street routes. Unity builds the day's schedule from their ID and the saved game day. School, shifts, weekends, errands, breaks and family time change who is out. Longer trips use historical congestion near the home. The same clock reconstructs the same population on reload, including overnight shifts. Existing household saves still work.

## Meet your neighbours

![An outing to Ahsan Manzil](docs/outing.png)

Pick a pin or search the [city map](docs/map.png). At an encounter, choose a shared activity or stay for a chat. Each housemate builds their own friendships. At 25 friendship, open **Activities → Neighbours** to call that person. Switch portraits during an outing to see the other housemate's day.

The city is represented by the home and individual outing scenes. Eleven destinations use their own landmark models. Other sites use representative buildings or a park. The apartment, people, shop assignments, prices, travel times and finances are simulation details. Locations are approximate.

The game saves every 45 seconds, on quit and through **Menu → Save & resume**. On macOS the save is in `~/Library/Application Support/Buriganga/Dhaka Life/household.json`. There is no import of earlier game saves.

## Build and verify

On Apple silicon, with the editor closed, run these commands from the project root. Set `UNITY` to the editor executable if it is installed elsewhere.

```sh
python3 Tools/check_data.py
Tools/build-mac.sh
```

The Python check uses the standard library. It reconciles census totals, checks the grid and verifies each of the 25,228 baked paths against the street graph. It also validates database hashes, place names and coordinates, congestion profiles, shop assignments, Bangla clips and credits. The build runs **Dhaka → Run simulation checks**, builds the player and verifies an ad hoc signature. The local build is for Apple silicon and has no Apple notarization.

To generate preview images without touching the household save, run the following command. The player captures full-body and close-up views, the apartment and six household activities. It logs the capture directory, checks the 3D camera in all 150 neighbourhoods, verifies a moving resident and returns to the live map before exiting.

```sh
"build/Dhaka Life.app/Contents/MacOS/Dhaka Life" -lifePreview -screen-fullscreen 0 -logFile "$PWD/build/player.log"
```

## Offline Dhaka data

The player bundles the contents of [Assets/StreamingAssets/Dhaka](Assets/StreamingAssets/Dhaka). The remaining [source scenery](scenery) is retained outside Unity's import tree.

| File | Contents |
| --- | --- |
| dhaka.bin | Original DHK1 database with 140,255 street segments, 4,032 street name entries and 3,533 water and park polygons. The reader ignores historical game metadata. |
| places.json | All 201 location anchors from the binary header, including 150 districts, 11 landmarks and 40 other sights |
| shops.json and catalog.json | 64 shop sign assignments, 61 food, lodging and retail records with Bangla and English names, historical prices and stock groupings |
| congestion.json | City and 81 local profiles with 96 half-hour values each, plus 1,591 projected sample points. Outing estimates combine distance with the city and nearest local profiles. |
| dialogue.json and speech.bin | Original 92 stories and 285 voiced lines with two readings each. Ten excerpts are playable in encounters. |
| census.json | Nine regional profiles, 50 thana totals and 150 neighbourhood associations |
| density.json | All 3,657 WorldPop cells in map coordinates, with density in residents per square kilometre |
| venues.json | 10,553 business records followed by 5,287 public venues, with coordinates, categories and original name fields |
| routines.bin | Household and resident IDs by record order, sampled ages and roles, venue references and A* paths through the original graph |
| Models | Eighteen original GLBs. The Unity reader uses the painted main meshes. |

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), available under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Congestion profiles adapt Sadia Tabassum's [Dhaka Traffic Data](https://doi.org/10.17632/phkvy2xwrt.1). See [attribution and licences](ATTRIBUTION.txt) for the original source notes, price references, voice credits and font licences.


### Rebuilding the population data

The data is bundled. These optional steps use Python 3.11+ and the original supplied archive. The extractor reads data literals without executing the archived game. The generator uses a fixed seed. The original raster and government PDFs are unnecessary for this process.

```sh
python3 Tools/recover_population.py /path/to/Dhaka-Drive-Offline.zip
python3 Tools/seed_city.py
python3 Tools/check_data.py
```

The census dictionaries were converted to arrays keyed by name or ID. Density values were expanded from hundreds of residents per square kilometre to full units. The OSM venue tables were combined in their original order. The source grid and census reference year are both 2022. The map and venue data reflect the supplied December 2026 extract. The simulation combines those snapshots for gameplay.
