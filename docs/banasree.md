# Banasree · Road 5

The first graphics benchmark follows **200 metres of Road 5** through the junction with Avenue 03. It ends just before Road 4/A. Use [the packaged replay](../Unreal/README.md#road-5-graphics-baseline) to compare a graphics change against the same walk and drive.

![Route from a parked sedan west of Avenue 03 past the restaurant, home gate and tea house to Road 4/A](banasree-road-5.svg)

## What comes from the map

[OpenStreetMap contributors](https://www.openstreetmap.org/copyright) supplied the underlying road geometry and venue points under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). See the [extract and projection notes](../ATTRIBUTION.txt). The coordinates below use local metres east and south. The game compresses horizontal distances to 0.08 world units per map metre.

- [dhaka.bin](../Unreal/Data/City/dhaka.bin) gives the two connected Road 5 links from (2882, 4139) through (3114, 4231) to (3254, 4275). The drive follows the last 65 m of the western link and the first 135 m of the eastern link. The sedan starts in the left lane, two map metres from the centreline.
- [venues.json](../Unreal/Data/City/venues.json) places a restaurant called Delic Dish at (3093, 4240). The game uses this point for the centre of a fictional Hotel Neelima branch. Its footprint, entrance, name, menu, service and opening times are game design choices. The point cannot verify the current business or its boundaries.
- The first apartment entrance and Shital Tea House are generated locations. The simulation supplies people, surface wear, utility lines, weather and traffic. The street network is simplified and unsuitable for navigation.

The capture runner checks both Road 5 links, the Avenue 03 and Road 4/A crossings and the restaurant record, then saves them in `map.json`. The native test checks the cooked road names, asphalt along the lane, paving at the restaurant entrance and clearance from nearby obstacles. Reducing the fictional building’s depth from 10 m to 8 m left a 0.48 m gap to the nearest tree’s collision box. The mapped centre stayed fixed. The branch is added after the supplier network and original lots so the Monday outage and lunch detour keep their existing routes.

## Replay the route by hand

1. Choose Banasree building 1 and take the stairs down. Open the gate and look across Road 5 toward the east. In the Local guide, pin the tea counter.
2. Cross to Shital Tea House. In the morning, watch the vendor serve a customer. Go inside and pack one milk tea for Tk 20. Check your wallet and bag.
3. Walk west past the gate and across Avenue 03. Enter the restaurant on the south side. The Local guide’s kitchen pin still leads to the district supplier’s restaurant farther away. Use the Road 5 entrance for this test.
4. The replay starts with the sedan parked 65 m west of Avenue 03. In normal play, first bring the car there from its usual space near home. Drive east past both shops, stop before Road 4/A and walk back to the gate. Check the parked car after reloading.

The replay uses normal walking, interaction, purchase and driving code. It stages the starting time and parking space, synchronizes the outdoor service animation, and controls the camera. The tea house is quieter during dinner service. The exterior exchange is between a vendor and another customer. The player buys tea inside.

## Measurement method

The original package could capture individual apartment, Local guide, lighting and weather scenes. Its nearest district kitchen was about 1.67 km from the tea counter. The first complete, paired baseline therefore uses the instrumented Development package with the nearby branch.

Both profiles use Metal at 1440 × 900 with temporal anti-aliasing, offscreen, sound and VSync disabled. M4 uses 75% scale, two shorter shadow cascades, two headlight beams and simplified effects. High uses 100% scale, three longer cascades, six beams, ambient occlusion, bloom, screen-space reflections and the existing mirrored wet-road capture.

Frame times are elapsed wall time between controller ticks. The replay advances by 50 ms per tick or 100 ms for street walking. Those simulation steps are independent of measured frame time. The first 37 intervals and each screenshot interval plus the next two are excluded. The 95th percentile uses nearest rank. The stall count includes measured intervals over 50 ms. Peak memory is Unreal’s sampled process physical footprint, including setup. Vehicle counts cover local traffic, including cars outside the view. The character count covers submitted character draws.

Each recording saves the camera position, forward and up vectors, vertical field of view, fractional game minute, weather, traffic, character count, output dimensions and effective render scale. The comparison page checks paired checkpoint metadata before putting screenshots on the same slider. Camera coordinates are local to the active scene. Use the street coordinate system only outdoors.

## Apple M4 results

On a 16 GiB Apple M4, use **M4** for play. High shows more reflected light on wet asphalt. The gate columns compare the first step outside at frame 267 before and after the playtest fixes. Other timing columns and memory are from the updated build.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Gate before ms | Gate after ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 14.28 | 17.20 | 16.48 | 1 | 3,838 | 267 | 42 |
| M4 | Sunset | 22.87 | 29.15 | 30.65 | 0 | 3,849 | 201 | 42 |
| M4 | Night | 23.89 | 31.11 | 32.82 | 3 | 3,862 | 221 | 80 |
| M4 | Monsoon | 16.40 | 23.55 | 24.24 | 1 | 3,810 | 200 | 44 |
| High | Daylight | 19.81 | 23.96 | 22.93 | 0 | 3,879 | 301 | 44 |
| High | Sunset | 31.18 | 39.83 | 42.17 | 1 | 3,878 | 316 | 64 |
| High | Night | 29.90 | 39.85 | 41.85 | 2 | 3,889 | 227 | 68 |
| High | Monsoon | 36.16 | 41.99 | 45.46 | 3 | 3,946 | 316 | 74 |

Each timing comes from one packaged run per profile and condition. The earlier gate measurements come from a repeat run after background memory pressure eased. The shallower restaurant changed the walk to the car by two ticks. Use the [36 updated camera and scene checkpoints](g1-checkpoints.csv) for future comparisons. The two graphics profiles matched at every checkpoint.

### What changed in the playtest

The game prepares meshes, textures and road collision while the player is inside. It checks a 1.5 ms time budget before starting each asset. An individual asset can take longer. Stepping outside immediately still loads missing assets on demand.

Unreal now updates skylight captured from the atmosphere incrementally where supported. Previously the sky refreshed every 30 in-game minutes, about every 7.5 seconds at normal apartment speed. On M4 in daylight the first such interval at frame 187 fell from 65 ms to 8 ms.

### Provisional budgets for the next graphics pass

Run on the same hardware and settings with low background load. Check each condition separately. Allow a small margin above the slowest observed median and 95th percentile. Apply the 95th-percentile limit to the drive on its own as well as the whole route.

| Profile | Median | 95th percentile | Peak process memory |
| --- | ---: | ---: | ---: |
| M4 | ≤ 25 ms | ≤ 33.33 ms | ≤ 4,096 MiB |
| High | ≤ 40 ms | ≤ 50 ms | ≤ 4,096 MiB |

Across the eight updated runs, 11 measured intervals exceeded 50 ms, all on foot. The longest was 138 ms on the walk to the sedan at night on High (frame 942). Track these stalls separately from the percentiles and check the gate, counter and approach to the car on the next pass.

### Visual comparison

| M4 at 75% | High at 100% |
| --- | --- |
| ![Wet Road 5 with pedestrians under umbrellas and an open drain on the left](g1-m4-rain.png) | ![The same drive with stronger reflections along the kerbs and under the sedan](g1-high-rain.png) |

- From the gate, daylight separates the tea shop from the shaded pavement. On High the canopy edge and sign are clearer and tree shadows extend farther. At night the sign stays readable but faces and the dashboard lose detail.
- In the rain, High reflects the bright sky and buildings along the kerbs. M4 shows a lighter grey road with less reflection, visible puddles and an open drain. At this checkpoint the traffic simulation had 160 vehicles, 141 moving.
- In the consecutive daylight driver views the dashboard stays in place and the pedestrians advance. Fine cable and foliage edges are rougher on M4. Two frames cannot establish stability over a turn or a full drive.
- At the daytime handoff the saucer now rests on the palms. The characters aim at a shared height and hold their reach until the transfer finishes. Finger articulation still needs a closer look in G3.

The replay covers a single eastbound drive and an on-foot return. The reverse drive, reference-photo comparison, extended motion review and [full-day playtest](../ROADMAP.md#first-playable-milestone) remain open.
