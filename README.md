# Dhaka Life

Create a character, choose a home in one of 150 neighbourhoods and explore Dhaka. Follow residents through their day or run a bus service. This offline simulation runs in native C++ on Unreal Engine 5.9.

![Sadarghat in the morning](docs/street.png)

**Online playtest.** Open [PlayOnline.command](Unreal/PlayOnline.command) on the configured operator Mac to join the [private Linux world](docs/operations.md#private-linux-world) over Tailscale. The Linux service runs the native city simulation with PostgreSQL. Its [online phone](Unreal/README.md#online-city-services) connects work, friends, meetings, sport and daily routines. Public access has not opened. Regular Mac launches stay offline.

## Play on Mac

Open [DhakaLife.app](Unreal/Saved/StagedBuilds/Mac/DhakaLife.app) after packaging, or run [Play.command](Unreal/Play.command) with Unreal Engine installed. See the [Unreal guide](Unreal/README.md) for prerequisites, controls, saves and testing.

A fresh game opens the [character creator](Unreal/README.md#play-on-mac). The current build uses **DhakaNative10** and starts fresh if it finds an older save. Run `./Unreal/Play.command -solo` to use a separate save.

Press **P** or click **Phone** for the [nine phone apps](Unreal/README.md#phone). Click the minimap to search for a destination and pin it. The gold pin marks your destination, and the distance below the map updates as you walk.

Walk with WASD, hold **Control** to jog or **Shift** to sprint. Drag to turn and scroll to zoom. Press **C** to cycle shoulder views on foot and **V** to change outfits and hair colour. Tap **E** at an open shop to enter. Walk to the counter, a table or a display and tap **E** again. Return to the entrance mat to leave. Press **I** for the shared bag and **K** for the [household budget](Unreal/Economy.md). Press **M** to find a place, **L** to follow residents, **B** to run a bus line or **N** to go home. **Space** pauses the game.

In solo play, press **F** beside your sedan to drive. Use **WASD** to drive, stop and press **F** again to park. Press **M** to find your car or pin a destination. Press **B** to bargain for a rickshaw or find the public bus. See [Getting around](Unreal/README.md#getting-around) for details.

Find restaurants and groceries through **P → Marketplace → Find local shops**. Inside, click the gold marker or press **E** to order at a table, browse groceries or use the stove. Bring ingredients home to [stock the pantry and cook](Unreal/README.md#food-and-cooking).

In solo play, press **M**, choose a neighbourhood and open **[Local guide](Unreal/README.md#local-guide)**. Pin a tea counter or kitchen and match the canopy to the stripe count and colours shown on the phone. The guide shows prices, stock and busy hours for all 150 neighbourhoods.

In solo play, approach the left table at a tea shop, press **E** and introduce yourself to a named customer. Talk again to exchange numbers. Open **P → Messages → Acquaintances** and choose their name to [plan dinner](Unreal/README.md#dinner-with-a-resident).

For solo [work and rentals](Unreal/README.md#work-and-rentals), open **P → Careers → Courier jobs and tea stalls**. Pin a tea counter, press **E** there and choose a delivery or rent a stall. Check your apartment rent in **Marketplace** and your earnings in **Wallet**.

Open **P → Messages → Sports club** in solo play to pin the nearest [neighbourhood club](Unreal/README.md#sports-clubs). Walk to the pin and play cricket, carrom or badminton against a local player or someone whose number you saved.

Open **P → Calendar → City events** in solo play for [neighbourhood gatherings](Unreal/README.md#city-events), shop breaks and festival locations. Follow a pin on foot and tap the street banner to join. Crowds can change your rickshaw route and the time a friend can meet.

Open **P → Calendar → City services** to [track disruptions](Unreal/README.md#city-services) in solo play. Check the lift and water tank, pin a flooded road and see when a restaurant expects its next delivery. On tournament Saturdays, **City events** lets you watch or play cricket.

[Neighbourhood counters](docs/art-direction.md#g10-in-the-game) · [Creator, HUD and phone](docs/art-direction.md#g9-in-the-game) · [Apartments, shops and food](docs/art-direction.md#g7-in-the-game) · [City map](docs/g9-city.jpg) · [Resident](docs/resident.png) · [Night street](docs/night.png) · [Banani avenue](docs/banani.png) · [Ramna from above](docs/ramna.png)

## Build and verify

Run these commands from the repository root.

```sh
python3 Tools/check_data.py
./Unreal/test-native.sh
./Unreal/build-mac.sh --package
```

The [animation replay](Unreal/README.md#g8-animation) follows a walk downstairs, a tea handoff, a rickshaw ride and a conversation over dinner. See the [character animation guide](Unreal/README.md#character-animation) for the shared Animation Blueprint and terrain-aware foot placement.

### How the population works

* The [Bangladesh Bureau of Statistics 2022 census](https://file.portal.gov.bd/media/a843c98f-964e-4de5-a7a4-f0732be76fa2/uploaded-files/2024-01-31-15-51-b53c55dd692233ae401ba013060b9cbb.pdf) counted 5,990,723 people in Dhaka North and 4,305,063 in Dhaka South. The simulation assigns all **10,295,786** people to 135 neighbourhoods, preserving each of the 50 thana totals. Another **2,318,377** people are estimated from the residential grid for the 15 outlying neighbourhoods. Press **L** for the combined population of **12,614,163** and its live activity breakdown.
* [WorldPop's constrained Bangladesh 2022 grid](https://hub.worldpop.org/geodata/summary?id=72492) was aggregated in the supplied offline edition into blocks about 425 × 461 metres. Each block's mass is split among eligible street nodes before sampling homes. The association of nodes with their closest neighbourhood anchor approximates geographic boundaries. This grid models where people live. It cannot measure pedestrian traffic.
* The 12,614 named residents are included in those totals and share 3,637 synthetic households. Age sampling combines regional decade totals and local under-ten proportions. Names, family groups, ages within bands, employment, opening hours and daily choices are fictional. An assignment to a mapped venue says nothing about its actual patrons or employees.
* Each named resident has two precomputed street routes. The simulation builds the day's schedule from their ID and the saved game day. School, shifts, weekends, errands, breaks and family time change who is out. On [longer journeys](Unreal/README.md#resident-journeys), named residents compare walking, negotiating a rickshaw fare and catching one of your buses. A delayed bus can make someone late for work and change the route they choose tomorrow. Saves keep journeys in progress, including overnight shifts.
* The rest of the population has stable IDs and shares the named residents’ timetables with staggered start times. Only nearby passersby need 3D characters. Their pavement locations are estimates based on home and destination districts, residential density, nearby trip endpoints and points of interest. Passersby can give directions. Personal histories, friendships and detailed travel are limited to the named residents.
* [Nearby residents](Unreal/README.md#resident-behaviour) check crossings, greet passersby, chat with neighbours and browse shops. Press **L** and choose **Find a walker** to follow their current activity. Choose **People & shops** to message someone you’ve met or pin a familiar storefront. [Regular customers](Unreal/README.md#people-and-shops) get a discount and a Friday invitation.

## Offline Dhaka data

Edit the tables and models in [Unreal/Data/City](Unreal/Data/City). The next launch through [Play.command](Unreal/Play.command), Play In Editor session, native test or Mac build automatically refreshes `Unreal/Content/Runtime/Dhaka.dhk` when inputs change. Run `python3 Unreal/bake.py` to refresh it on its own. Repackage to update an existing standalone app. See [how the bake works](Unreal/README.md#editing-the-city).

| File | Contents |
| --- | --- |
| dhaka.bin | Original DHK1 database with 140,255 street segments, 4,032 street name entries and 3,533 water and park polygons. The reader ignores historical game metadata. |
| places.json | All 201 location anchors from the binary header, including 150 districts, 11 landmarks and 40 other sights |
| [world.json](Unreal/Data/City/world.json) | [World generation](Unreal/README.md#world-generation) seed, building profiles, tree mix, street furniture, [lot overrides](Unreal/README.md#lot-editor) and [free-form placements](Unreal/README.md#free-form-placements) |
| contacts.json | Ten neighbours, their home areas, English translations, replies, activities and [human voice clips](Unreal/Data/Media/Voices) |
| shops.json, stock.json and catalog.json | 64 shop sign assignments, 61 food, lodging and retail records with Bangla and English names, historical prices and stock groupings |
| congestion.json | City and 81 local profiles with 96 half-hour values each, plus 1,591 projected sample points. Outing estimates combine distance with the city and nearest local profiles. |
| dialogue.json and speech.bin | Original 92 stories and 285 voiced lines with two readings each. Kept for reference. Encounters now use [recorded Bangla speech](Unreal/Data/Bangla/CREDITS.txt). |
| census.json | Nine regional profiles, 50 thana totals and 150 neighbourhood associations |
| density.json | All 3,657 WorldPop cells in map coordinates, with density in residents per square kilometre |
| venues.json | 10,553 business records followed by 5,287 public venues, with coordinates, categories and original name fields |
| routines.bin | Household and resident IDs by record order, sampled ages and roles, venue references and A* paths through the original graph |
| art.bin | Offline wardrobe, hair, vehicles, furniture, plants and food from Quaternius and Kenney |
| Models | 32 original GLBs. The 16 street buildings supply reference dimensions and shop artwork. |
| [Blender modules](Tools/Blender/README.md) | [Buildings.blend](Tools/Blender/Buildings.blend) supplies the ground floors, bays, slabs and roofs for [procedural neighbourhood architecture](Unreal/README.md#modular-buildings). |

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), available under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Congestion profiles adapt Sadia Tabassum's [Dhaka Traffic Data](https://doi.org/10.17632/phkvy2xwrt.1). See [attribution and licences](ATTRIBUTION.txt) for the original source notes, price references, voice credits and font licences.


### Rebuilding the population data

The data is bundled. These optional steps use Python 3.11+ and the original supplied archive. The extractor reads data literals without executing the archived game. The generator uses a fixed seed. The original raster and government PDFs are unnecessary for this process.

```sh
python3 Tools/recover_population.py /path/to/Dhaka-Drive-Offline.zip
python3 Tools/seed_city.py
python3 Tools/check_data.py
```

The census dictionaries were converted to arrays keyed by name or ID. Density values were expanded from hundreds of residents per square kilometre to full units. The OSM venue tables were combined in their original order. The source grid and census reference year are both 2022. The map and venue data reflect the supplied December 2026 extract. The simulation combines those snapshots for gameplay.
