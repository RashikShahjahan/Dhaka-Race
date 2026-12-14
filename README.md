# Dhaka Life

Explore a continuous model of Dhaka, from launches on the Buriganga to the towers of Gulshan. Follow residents through the day, run bus services and manage a household in Sadarghat. This is an offline single-player Unity 6.7 simulation.

![Walking through Sadarghat](docs/street.png)

## Play

Open **build/Dhaka Life.app** on Apple silicon, or open the project in Unity **6000.7.0f1**, open **Assets/Scenes/Sadarghat.unity** and press Play. The city is built at startup from the bundled map, census, routes and scenery.

You start behind Maya on a street in Sadarghat. Use **WASD** to walk and drag to look around. Pick a housemate at home to explore as Maya or Rafi. Street exploration leaves their household plans running. Saved games reopen on foot near the last camera position.

Zoom out to see [Greater Dhaka](docs/citywide.png), then double-click an area to zoom back to street level. The camera tilts toward north-up as you pull back. Dark dots in the aerial view are residents on journeys. Use **Find a place** to search for a neighbourhood or landmark and choose **Explore 3D**.

| City controls | Action |
| --- | --- |
| WASD or arrows | Walk relative to the camera or pan when zoomed out. Moving stops following a person or bus. |
| Left-drag | Look around on foot or pan the overhead map |
| Scroll or + / − buttons | Zoom between a street and the whole city |
| Right-drag or Q / E | Look around or turn. When following, the camera eases back behind the walker or bus. |
| Citywide / Street | Fit Dhaka or return to a street near the centre. During route planning, Street keeps the map overhead. |
| M | Find a place |
| L | Inspect residents and home density |
| B | Open or close bus lines |
| Space | Pause or resume |
| 1, 2, 3 | City speed of 1×, 8× or 40× |
| Esc | Cancel the current operation, unfollow or pause |
| N | Go home or return to the neighbourhood from home |

At 1×, eight seconds pass per simulated minute. Pause carries across the street, Residents and Home. Press **Space** or select a speed to resume. **Find a walker** follows the nearest travelling resident. **See day** opens their schedule. A close-up room opens when the selected person is indoors. To follow someone at home, choose them in **Residents** and select **Follow in 3D**.

![Following a resident](docs/walker.png)

## Run a bus service

Choose **Run a bus line**, click a street for the first stop and click again at least 300 route metres away. Pan or zoom as needed. Review the path, passenger estimate and cost, then press **Launch**. Pick another end stop before launching to try a different route. A bus runs both ways automatically. Try 8× or 40× to see several arrivals.

![Planning a bus line from Sadarghat](docs/route.png)

Each of up to six lines uses a shortest path through the two-way street graph. This is a game approximation without vehicle access or one-way restrictions. The launch fee and fares use the household wallet. Costs depend on length, speed follows local congestion, and estimated ridership depends on density and the number of awake residents and travellers near the departing stop. Estimates do not move residents off their scheduled paths. The bus earns money at each terminus.

Use **Bus lines** to cycle through services, fit a route, follow a bus or retire a line. Retirement ends service without refunding the launch fee. Routes, progress, riders and earnings save with the household.

![Following a bus through Old Dhaka](docs/bus.png)

## Household

Choose **Home** to spend time with Maya and Rafi. You can also launch the player with `-home` to start here.

![Maya and Rafi at home in Sadarghat](docs/home.png)

The camera opens close to the housemates. Scroll in to follow the selected person or click their active portrait for a full-body view. **Fit** shows [the whole apartment](docs/flat.png). Press **F** to return to the opening camera distance.

[Character close-up](docs/portrait.png) · [Reading on the sofa](docs/reading.png)

Click the kitchen to cook, the desk to work, or the dining table to share a meal. Click a portrait to switch housemates. Each has a separate queue of four plans. If they want the same furniture, one waits. Shared plans require both people to be free. A new manual plan replaces the current autonomous activity.

| Control | Action |
| --- | --- |
| Tab | Switch housemate |
| A | Activities, food delivery and neighbours |
| M or front door | Explore Dhaka |
| L or City life | Watch residents across Dhaka |
| N or Explore 3D | Return to the city or follow the selected resident in 3D |
| Space | Pause or resume |
| 1, 2, 3 | Normal, 3× or 8× speed |
| Scroll / right-drag | Zoom / turn the view |
| Fit / F | Show the whole flat / return to character view |
| Esc | Close a panel or open settings |

Four game minutes pass per second at normal speed. Menus pause the clock, except for **City life** and **Explore 3D**. **Plans** shows remaining time and reservations. **Decor** changes textiles and offers permanent upgrades. Each upgrade adds 12 Fun when using that part of the home.

Both housemates use the same wallet. Plans reserve their costs. Cancelling an outing after an encounter still uses its fee. Up to Tk 250 of available money goes toward expenses at midnight. Cooking at home is free. Design practice and completed commissions increase skill, and higher levels pay more. Exhaustion or severe hunger halves a commission's pay.

## City model

Residents draw from 52 base designs across three age groups. Browse the cast in [part one](docs/residents.png), [part two](docs/residents-2.png) and [part three](docs/residents-3.png). A stable ID determines clothing colours and proportions. The [painted cycle rickshaws](docs/rickshaw.png) share the roads with green CNGs, buses and cars. See [model credits and conversion instructions](MODEL_CREDITS.md) for the free asset packs.

The same 12,614 fictional residents appear on the map and in the street simulation. The world uses the mapped roads, parks and waterways at a compressed scale. Buildings are procedurally aligned with street frontages using neighbourhood styles and population density. They are representative scenery. Vehicle sizes, waterfront launches, decorative pavement crowds and traffic are stylized. Only scheduled residents have individual profiles. At street level, you can slide along buildings and parked rickshaws. Nearby pedestrians step around you and each other. Moving vehicles can nudge people aside. These local adjustments leave resident schedules and bus timetables intact. Vehicles still follow their routes without checking for other vehicles.

![Gulshan at dusk](docs/dusk.png)

Interior activities use assigned cutaways near mapped routes, with short connecting walks from the pavement. Several people at the same street node may share one room. All resident journeys use a walking animation. The number of people in view varies by place and time of day.

![A classroom in Darus Salam](docs/school.png)

## Watch the city

Press **L** or click **Residents**. Each moving dot follows a fictional resident. Select one, choose **Follow** and speed up time to see the trip along mapped streets. **Household** cycles through the people who live at the same home. **Follow in 3D** takes you into the same person’s day at street level. To explore a particular part of Dhaka, choose a destination on the city map and click **City life**.

![The city on a Sunday morning](docs/city-life.png)

Switch to **Home density** to see [the residential estimates](docs/density.png). They stay constant throughout the day. The activity counts on the right change with the simulation. The **nearby** count includes simulated residents away from home within 650 metres of the scene's anchor. A small sample of passersby appears on the footway or in an outing scene. Click a passerby to see their day. Their character models move along local paths in the diorama. The [live map](docs/follow.png) shows their actual simulated route.

### How the population works

* The [Bangladesh Bureau of Statistics 2022 census](https://file.portal.gov.bd/media/a843c98f-964e-4de5-a7a4-f0732be76fa2/uploaded-files/2024-01-31-15-51-b53c55dd692233ae401ba013060b9cbb.pdf) counted 5,990,723 people in Dhaka North and 4,305,063 in Dhaka South. The simulation apportions 10,296 representative residents among the 50 thanas, roughly one per thousand people. Each thana contributes its population once across the 135 associated neighbourhoods. Another 2,318 residents represent the 15 outlying neighbourhoods, estimated separately from the residential grid.
* [WorldPop's constrained Bangladesh 2022 grid](https://hub.worldpop.org/geodata/summary?id=72492) was aggregated in the supplied offline edition into blocks about 425 × 461 metres. Each block's mass is split among eligible street nodes before sampling homes. The association of nodes with their closest neighbourhood anchor approximates geographic boundaries. This grid models where people live. It cannot measure pedestrian traffic.
* The 12,614 residents share 3,637 synthetic households. Age sampling combines regional decade totals and local under-ten proportions. Names, family groups, ages within bands, employment, opening hours and daily choices are fictional. An assignment to a mapped venue says nothing about its actual patrons or employees.
* Each resident has two precomputed street routes. Unity builds the day's schedule from their ID and the saved game day. School, shifts, weekends, errands, breaks and family time change who is out. Longer trips use historical congestion near the home. The same clock reconstructs the same population on reload, including overnight shifts. Existing household saves still work.

## Meet your neighbours

![An outing to Ahsan Manzil](docs/outing.png)

Pick a pin or search the [city map](docs/map.png). An encounter pauses time even when you're on the street or watching Residents. Choose a shared activity or stay for a chat to return to your previous view. If you quit before answering, the choice reopens on reload. Each housemate builds their own friendships. At 25 friendship, open **Activities → Neighbours** to call that person. Switch portraits during an outing to see the other housemate's day.

The optional household outings still use individual scenes. Eleven destinations use their own landmark models. Other sites use representative buildings or a park. The apartment, people, shop assignments, prices, travel times and finances are simulation details. Locations are approximate.

The game saves every 45 seconds, on quit and through **Menu → Save & resume**. On macOS the save is in `~/Library/Application Support/Buriganga/Dhaka Life/household.json`. There is no import of earlier game saves.

## Build and verify

On Apple silicon, with the editor closed, run these commands from the project root. Set `UNITY` to the editor executable if it is installed elsewhere.

```sh
python3 Tools/check_data.py
Tools/build-mac.sh
```

The Python check uses the standard library. It reconciles census totals, checks the grid and verifies each of the 25,228 baked paths against the street graph. It also validates database hashes, place names and coordinates, congestion profiles, shop assignments, Bangla clips and credits. The build runs **Dhaka → Run simulation checks**, builds the player and verifies an ad hoc signature. The local build is for Apple silicon and has no Apple notarization.

To generate preview images without touching the household save, run the following command. The player captures full-body and close-up views, the apartment and six household activities. It logs the capture directory, captures city and bus views, tests walking, pedestrian contact and camera rotation, checks the 3D view in all 150 neighbourhoods, follows a moving resident and returns to the live map before exiting.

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
| art.bin | Offline wardrobe, hair, vehicles, furniture, plants and food from Quaternius and Kenney |
| Models | 32 original GLBs. Street buildings use embedded façade textures, signs and balcony details. Unity adds shop displays and rooftop gardens at load time. |

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), available under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Congestion profiles adapt Sadia Tabassum's [Dhaka Traffic Data](https://doi.org/10.17632/phkvy2xwrt.1). See [attribution and licences](ATTRIBUTION.txt) for the original source notes, price references, voice credits and font licences.


### Rebuilding the population data

The data is bundled. These optional steps use Python 3.11+ and the original supplied archive. The extractor reads data literals without executing the archived game. The generator uses a fixed seed. The original raster and government PDFs are unnecessary for this process.

```sh
python3 Tools/recover_population.py /path/to/Dhaka-Drive-Offline.zip
python3 Tools/seed_city.py
python3 Tools/check_data.py
```

The census dictionaries were converted to arrays keyed by name or ID. Density values were expanded from hundreds of residents per square kilometre to full units. The OSM venue tables were combined in their original order. The source grid and census reference year are both 2022. The map and venue data reflect the supplied December 2026 extract. The simulation combines those snapshots for gameplay.
