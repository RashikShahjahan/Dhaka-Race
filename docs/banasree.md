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

## G2 shoulder camera

In a solo game press **C** in the apartment, walk through the door, take the stairs and cross to Shital Tea House. Switch shoulders with **C** as you leave. Look along the pavement and enter the restaurant. Another press restores the centred view. **F** resets the camera inside either building.

The [shoulder replay](../Unreal/README.md#shoulder-camera-playtest) uses the same movement, prices, game clock and parking space as G1. It adds three views before the gate and uses the playable camera for the exterior exchange. The original replay still cuts to a close shot of the saucer. Compare the drive directly with G1. On foot the new framing changes how much street geometry the renderer sees.

The first pass brought the camera so close behind the player that his head covered part of the cup. The revised camera keeps a wider angle to the side as it moves in. Both hands and the cup are visible at the daylight checkpoint, though the player still blocks most of the seller. The native replay checks the line between the camera and the handoff against the player's head. Separate checks cover a closed door, the open passage, a descending lift, a parked car and a walker passing behind the player.

### Framing the tea handoff

At street zoom, stop facing an outdoor exchange at a busy Local guide storefront. The camera moves beside the selected shoulder and turns back towards the pair. The shorter distance leaves room for walkers to pass behind the lens. The collision checks still run. Turning away or moving releases the close view. The change scales down on narrow displays and switches off inside.

| Earlier M4 view | Updated M4 view |
| --- | --- |
| ![The player obscures the seller at frame 401](g2-m4-handoff.png) | ![Both faces, hands and cup in view at the same point in the exchange](g2-counter-day.png) |

These are packaged daylight views at frame 401. The earlier camera repeatedly pulled in as pedestrians crossed behind the player. Over frames 391–424, after the turn towards the shop, the largest distance between successive camera positions fell from **0.429 to 0.0012 street units**. Five steps exceeded 0.1 units before the change and none did afterwards. This measures camera motion independently of frame time.

The native replay checks face positions, clearance from the player's head and movement between frames throughout that interval. A separate daylight test switches to the left shoulder and looks away. The original G1 replay retains its inspection shot.

### Character review

The first night close-up exposed a dark face against the lit kitchen window. The shoulder view uses the existing character lighting channel to add soft, warm light in the flat and shops. It turns off in an apartment power cut.

The second pass keeps the shared skeleton. The selected player has a narrower jaw and crown, more relief around the nose and cheeks, darker irises and a finer fabric weave. The first daylight test showed strong glare on the eyes and a step across each brow. The revised material limits highlights to the iris, and the importer now shapes the full brow strip while excluding hair strands.

| M4 at night, frame 16 before | Same camera after |
| --- | --- |
| ![Original player under the kitchen light](g2-m4-portrait.png) | ![Revised player under the kitchen light](g2-player-night.png) |

![Revised player by the kitchen window in daylight on High](g2-player-day.png)

From the front, the eyes look wide, the beard follows a sharp V and the upper arms still meet the shirt at a pronounced seam. The collar and sleeve trim are legible. The character still looks stylized at conversation distance.

The four original designs had empty clothing masks. The [wardrobe check](../Unreal/README.md#shoulder-camera-playtest) now shows each in its original colours and in teal with cream trim. In 16 packaged stills on High, the fabric and trim changed while the skin, gold necklace and buttons retained their colours. The first daylight preview once showed an empty kitchen. The packaged launcher now allows the first portrait to wait for the rendering pipeline. Both repeat runs included all four people and wrote no household saves.

| Original colours | Teal and cream |
| --- | --- |
| ![Original red outfit with orange drape](g2-outfit-original.png) | ![Recoloured outfit with gold necklace intact](g2-outfit-teal.png) |

### Maya and Rafi

[Compare the packaged characters](g2-casting.html) with the previous build and the original Studio outfits. [Maya and Rafi’s new heads](../MODEL_CREDITS.md#maya-and-rafi) use Mint’s textured South Asian busts, scaled and fitted to the collars of their first outfits.

| Maya | Rafi |
| --- | --- |
| ![Maya with gold earrings and a red and gold sari](g2-sari-close.png) | ![Rafi with swept hair and an embroidered navy panjabi](g2-panjabi-close.png) |

Maya has long side-swept waves, a red bindi and a nose stud. Rafi has a swept forelock and a short beard. Both use a stylized skin palette, softly rounded profiles and expressive eyes. The irises move behind the lids during a blink. The mouth and cheeks move with speech and expressions. Cloth dyes leave the earrings, skin and hair unchanged.

The indoor shoulder camera uses a cooler fill during daylight and lighter contact shadows around the eyes and nose. The extra [portrait camera](../Unreal/README.md#maya-and-rafi) changes framing and focus while keeping the gameplay gaze. The game still uses the shared skeleton. Loose hair and fabric move with the body and have no independent collision simulation.

The packaged Mac build produced 40 frames across five runs at 1440 × 900 on High. These covered daylight portraits, the shoulder view, night portraits and the original Studio meshes, each with two dye options. The fifth run captured a smile, side glance, blink and speech pose for each character. The game checked skeletal animation, gaze and body motion without writing a household save. The performance measurements below predate the new heads.

### G2 performance

#### Camera pass

Both profiles matched at all [48 shoulder checkpoints](g2-checkpoints.csv). The 36 views shared with G1 kept the same frame, time, weather, traffic, character count and display dimensions. The three driving cameras also matched G1 in each condition. Each row is one packaged run on the 16 GiB M4 at 1440 × 900 using the G1 measurement method. The three additional screenshots exclude a few more intervals from timing.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 13.79 | 16.16 | 15.53 | 1 | 3,837 |
| High | Daylight | 19.35 | 22.00 | 21.47 | 0 | 3,875 |
| M4 | Sunset | 21.56 | 27.91 | 28.91 | 4 | 3,852 |
| High | Sunset | 31.13 | 39.05 | 42.02 | 6 | 3,882 |
| M4 | Night | 23.19 | 30.55 | 32.39 | 2 | 3,847 |
| High | Night | 29.17 | 37.53 | 40.50 | 12 | 3,890 |
| M4 | Monsoon | 18.23 | 28.79 | 30.45 | 3 | 3,818 |
| High | Monsoon | 38.72 | 46.41 | 49.15 | 20 | 3,962 |

All eight runs in the table met the provisional budgets. There were 48 intervals over 50 ms, up from 11 in the G1 sample. High in rain left less than a millisecond of margin on the drive. At the gate, umbrellas still hide parts of the shop sign.

A 256 ms stall on the M4 sunset walk home prompted a second run. The scene and camera metadata matched for all 1,576 recorded rows. Frame 1502 took 28 ms on the repeat and no interval exceeded 50 ms. The repeated drive's 95th percentile reached **33.74 ms**, above the 33.33 ms M4 budget. The cause of the variation remains open. Check sustained performance before adding more costly character details.

#### Player and wardrobe pass

The revised package repeated all eight routes after compilation and native testing finished. The 48 checkpoint rows matched the camera pass byte for byte. All 13,046 frame records also matched after excluding elapsed time and memory. This includes every camera position, vehicle count and character count recorded by the replay.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 19.12 | 41.74 | 37.63 | 19 | 3,847 |
| High | Daylight | 25.86 | 46.88 | 45.97 | 45 | 3,879 |
| M4 | Sunset | 26.56 | 56.51 | 52.32 | 112 | 3,856 |
| High | Sunset | 35.48 | 72.35 | 95.12 | 408 | 3,904 |
| M4 | Night | 26.49 | 51.20 | 77.00 | 92 | 3,867 |
| High | Night | 35.24 | 63.82 | 66.45 | 332 | 3,892 |
| M4 | Monsoon | 20.02 | 39.18 | 38.84 | 19 | 3,821 |
| High | Monsoon | 42.82 | 94.68 | 102.37 | 607 | 4,049 |

Only High in daylight met all the timing targets. Across the eight runs, 1,634 measured intervals exceeded 50 ms. Peak memory stayed under 4,096 MiB. In M4 daylight, median time in the apartment went from 8.4 to 8.5 ms, at the gate from 13.7 to 29.1 ms and on the drive from 14.1 to 21.6 ms. The slowdown extends beyond close views of the player.

Another process was using CPU during the daylight sample. These runs establish a timing problem under the observed load. They cannot isolate how much the player material or the denser meshes contributed. Repeat both builds under comparable low background load before accepting G2 performance.

#### Counter camera pass

The [updated 48 checkpoints](g2-counter-checkpoints.csv) match between M4 and High. Compared with the player and wardrobe pass, only the camera position and orientation changed at the daylight, sunset and rain handoffs. The stall is quiet at night and the normal shoulder framing remains active. The rain image shows part of an umbrella at the top while both faces and the cup remain visible.

The table covers the camera change before the Mac rendering adjustment below. High in rain required a retry. All eight runs exceeded at least one timing limit. Peak memory stayed within budget.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 30.05 | 43.18 | 43.18 | 17 | 3,849 |
| High | Daylight | 37.37 | 53.66 | 55.39 | 120 | 3,891 |
| M4 | Sunset | 44.09 | 62.25 | 67.22 | 458 | 3,869 |
| High | Sunset | 56.31 | 77.96 | 80.56 | 892 | 3,966 |
| M4 | Night | 40.80 | 56.79 | 58.87 | 271 | 3,862 |
| High | Night | 52.41 | 75.10 | 84.89 | 839 | 3,997 |
| M4 | Monsoon | 28.79 | 44.44 | 45.83 | 27 | 3,871 |
| High | Monsoon | 45.63 | 85.83 | 83.69 | 639 | 3,999 |

Just before the change, the earlier package repeated daylight with 95th percentiles of 26.60 ms on M4 and 35.80 ms on High. The slower runs also affected the apartment and drive, where the new view was inactive. A separate process used about one CPU core during a daylight spot check. Background load varied, so the timing differences cannot be attributed to the camera alone.

An M4 daylight preview and the first High rain run crashed while Unreal was cleaning up the render graph. Both stacks showed `FSceneExtensionsUpdaters::End` waiting on six tasks. The UE 5.9 Nanite material updater matches that task count in the Development game. As a precaution, [MacEngine.ini](../Unreal/Config/Mac/MacEngine.ini) sets `r.Nanite.MaterialBuffers.AsyncUpdates=0` to run those updates synchronously on Mac.

#### Mac rendering retest

The repackaged game confirmed the setting was active on all eight runs. Each run met the median, route and drive 95th percentile and memory limits. Six intervals exceeded 50 ms. All 13,046 frame records matched the previous package after excluding elapsed time and memory.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 13.55 | 16.02 | 15.58 | 0 | 3,838 |
| High | Daylight | 19.03 | 22.30 | 21.92 | 0 | 3,872 |
| M4 | Sunset | 20.59 | 28.33 | 29.54 | 1 | 3,876 |
| High | Sunset | 27.34 | 34.04 | 36.15 | 0 | 3,897 |
| M4 | Night | 21.06 | 26.46 | 28.26 | 0 | 3,847 |
| High | Night | 29.07 | 34.65 | 38.62 | 1 | 3,887 |
| M4 | Monsoon | 17.90 | 26.23 | 27.12 | 2 | 3,813 |
| High | Monsoon | 30.10 | 36.60 | 37.64 | 2 | 3,965 |

No crash recurred in this set. The two affected cases ran first, followed by the other six. Background activity was uncontrolled, so these measurements cannot isolate the effect of the setting. Repeat under sustained load before closing the stability issue.

## G3 characters

The packaged Mac Development build ran at 1440 × 900 on an Apple M4 with 16 GiB of memory. The [48 shoulder checkpoints](g3-checkpoints.csv) matched between M4 and High. The route covers the apartment, stairs, gate, tea exchange, dining area and drive. See the [character gallery instructions](../Unreal/README.md#g3-characters) for the separate wardrobe, hand and seat tests.

Across 13,046 frame records, the route, weather, crowd and traffic fields matched the G2 Mac rendering retest. The wider shoulder offset changed the camera during the corner, handoff, counter, dining and departure sequences. Each completed run met the route median, route and drive 95th percentile and peak memory targets. Six measured intervals exceeded 50 ms.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 11.13 | 12.39 | 12.21 | 0 | 3,354 |
| High | Daylight | 15.47 | 17.00 | 16.94 | 1 | 3,917 |
| M4 | Sunset | 16.13 | 19.60 | 20.70 | 0 | 3,880 |
| High | Sunset | 21.96 | 26.88 | 27.75 | 0 | 3,916 |
| M4 | Night | 15.81 | 19.15 | 20.28 | 0 | 3,879 |
| High | Night | 22.48 | 27.54 | 29.21 | 2 | 3,912 |
| M4 | Monsoon | 12.94 | 19.04 | 19.32 | 0 | 3,441 |
| High | Monsoon | 28.59 | 35.48 | 36.95 | 3 | 4,005 |

The first High daylight and High monsoon launches quit before writing a game log. Both Mac crash reports show Unreal's `FLLMTracker::PopTag` during an AppKit transaction with `-ansimalloc` active. Both runs completed on the next launch. The table covers completed runs only. The intermittent startup crash remains open.

## G4 architecture

The Mac Development package ran offscreen on an Apple M4 with 16 GiB of memory at 1440 × 900 using Metal. M4 uses 75% render scale and High uses 100%. Both profiles used the shoulder replay. The city archive had SHA-256 `a424e7879ee08fb3e5615eb36855978c88153802b28bc82f814c31d8c166d0fd`.

All 13,046 rows matched G3 outside the timing and memory columns, including movement, traffic, weather and camera. The [48 checkpoints](g3-checkpoints.csv) are unchanged. The [district gallery](art-direction.md#g4-in-the-game) uses separate runs with the same [camera records](g4-districts.csv) on both profiles.

| Profile | Condition | Mean ms | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 10.88 | 11.49 | 13.57 | 12.90 | 0 | 3,364 |
| High | Daylight | 17.06 | 17.53 | 26.08 | 25.83 | 6 | 3,915 |
| M4 | Sunset | 16.12 | 18.16 | 22.05 | 23.06 | 2 | 3,991 |
| High | Sunset | 22.13 | 24.93 | 31.00 | 32.15 | 6 | 3,923 |
| M4 | Night | 16.99 | 17.97 | 23.71 | 24.28 | 10 | 3,962 |
| High | Night | 21.50 | 24.07 | 29.06 | 30.49 | 3 | 3,887 |
| M4 | Monsoon | 13.93 | 13.82 | 23.08 | 23.61 | 1 | 3,330 |
| High | Monsoon | 25.96 | 28.79 | 35.72 | 36.85 | 3 | 3,967 |
| M4 | Monsoon repeat | 13.69 | 13.75 | 21.36 | 21.23 | 1 | 3,425 |
| High | Monsoon repeat | 25.95 | 28.93 | 34.55 | 36.35 | 4 | 4,005 |

All eight runs and the two immediate monsoon repeats met the route median, route and drive 95th percentile and memory limits. The highest memory reading left 91 MiB of headroom.

The first eight runs had 31 intervals over 50 ms, up from six in the G3 sample. Eight occurred at the tea counter across seven runs, seven in the apartment, six at the corner, six getting into the car, two driving and one each at the gate and in the dining area. The longest was 158.71 ms at the counter on M4 at night (frame 427). Track the first few frames inside the tea house on the next pass. Comparing separate sessions does not isolate the cause.

Both monsoon repeats also stalled at the counter on frame 426. Together they had five intervals over 50 ms. One early lighting check exited during Mac startup in `FLLMTracker::PopTag` and completed on relaunch. The final two galleries, all ten timed runs and three extra gameplay checks launched on the first attempt. The startup issue remains open.

### Gameplay and simulation checks

All 201 spawn points and 450 apartment entrances passed the native checks. The 300 guide doors passed from both sides. Both native Road 5 camera modes verified the Tk 20 purchase, remaining stock, wallet and parked sedan after reload in daylight, sunset, night and rain. The packaged night checkpoint labelled “handoff” shows a passerby in front of the shop, as it does in G3. Use daylight to inspect the saucer.

Separate packaged replays covered the apartment door, street gate, stairs, lift, contact exchange, Tk 230 shared dinner, two groceries, pantry and cooking. These are staged visits. A continuous, unassisted full day across Banasree, Hatirjheel and Rampura remains a manual playtest.

The native CPU benchmark excludes Unreal and GPU rendering. Each sample measures a simulation tick and scene submission. The spawn test moves to a different place before every tick.

| Scene | Mean ms | 95th ms | 99th ms |
| --- | ---: | ---: | ---: |
| Street | 0.446 | 0.502 | 0.589 |
| Map | 0.242 | 0.315 | 0.353 |
| Apartment | 0.465 | 2.573 | 2.908 |
| All spawns | 9.675 | 19.378 | 24.039 |
| Dense traffic | 0.523 | 0.625 | 0.741 |
| Fast forward | 1.695 | 4.579 | 4.950 |

## G5 transport

The [transport gallery](art-direction.md#g5-in-the-game) covers street vehicles, boarding and the Buriganga launch. Road 5 follows the same shoulder route as G4. The packaged Mac Development game ran offscreen on an Apple M4 with 16 GiB of memory using Metal at 1440 × 900. M4 renders the scene at 75% and High at 100%. The city archive had SHA-256 `36cc42fefa39a6a8b5c8671dc5267a2c14b7d067299c36dd1f270add3b9f7a5f`.

### First pass

Six of eight runs missed at least one [budget](#provisional-budgets-for-the-next-graphics-pass). **Bold values exceed a limit.** All route medians passed. High at night reached 4,098 MiB near the end of the route, 2 MiB over the limit. The [48 checkpoints](g3-checkpoints.csv) and all 13,046 frame records matched G4 outside the timing and memory columns.

| Profile | Condition | Mean ms | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 15.67 | 13.92 | **34.71** | 32.85 | 37 | 3,371 |
| High | Daylight | 17.99 | 19.47 | 22.36 | 21.85 | 5 | 3,917 |
| M4 | Sunset | 17.96 | 20.23 | 25.53 | 27.32 | 2 | 4,003 |
| High | Sunset | 30.81 | 29.15 | **64.80** | **73.01** | 140 | 3,908 |
| M4 | Night | 21.25 | 20.67 | **41.40** | **55.96** | 50 | 3,882 |
| High | Night | 30.22 | 28.10 | **65.13** | **68.98** | 143 | **4,098** |
| M4 | Monsoon | 19.04 | 18.42 | **34.81** | **38.46** | 6 | 3,451 |
| High | Monsoon | 33.52 | 33.29 | **66.53** | **80.54** | 158 | 4,005 |

There were 541 measured intervals over 50 ms, up from 31 in the G4 session. Of these, 181 occurred while driving, 124 at the corner, 92 on the walk home and 69 approaching or entering the car. Eight occurred at the counter, the same count as before. The longest was 352.28 ms at the corner on High at sunset, frame 705. The separate sessions do not isolate the cost of the new vehicles.

### Sustained load

A second pass began with the two monsoon runs, followed by daylight, sunset and night. All 13,046 frame records again matched G4 outside timing and memory. The second pass had 699 measured intervals over 50 ms.

| Profile | Condition | Mean ms | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Monsoon | 19.55 | 18.13 | **36.04** | **35.29** | 19 | 3,346 |
| High | Monsoon | 33.84 | 33.06 | **67.17** | **76.44** | 171 | 4,016 |
| M4 | Daylight | 15.66 | 14.92 | 31.24 | 31.16 | 9 | 3,371 |
| High | Daylight | 23.86 | 20.29 | **51.07** | 49.52 | 88 | 3,927 |
| M4 | Sunset | 22.26 | 21.24 | **50.53** | **50.73** | 78 | 3,892 |
| High | Sunset | 29.23 | 28.28 | **57.45** | **67.78** | 103 | **4,118** |
| M4 | Night | 24.14 | 21.59 | **54.78** | **60.26** | 94 | 4,000 |
| High | Night | 29.60 | 27.89 | **63.96** | **72.13** | 137 | **4,098** |

Only M4 daylight met every limit on the second pass. Both profiles exceeded the driving limit at night and in monsoon rain on both passes. The highest memory reading was 4,118 MiB on High at sunset. All 16 timed runs and both final transport galleries launched on the first attempt. Earlier Mac startup crashes remain unresolved.

The native benchmark measures simulation and scene submission without Unreal or GPU rendering. Its dense traffic 95th percentile rose from 0.625 ms to 0.706 ms. This separate workload cannot explain the packaged frame times on its own. See the [G5 performance pass](#g5-performance-pass) for measured game thread, render thread and GPU time.

| Native scene | Mean ms | 95th ms | 99th ms |
| --- | ---: | ---: | ---: |
| Street | 0.439 | 0.487 | 0.666 |
| Map | 0.231 | 0.253 | 0.347 |
| Apartment | 0.444 | 2.425 | 2.715 |
| All spawns | 9.806 | 19.254 | 26.317 |
| Dense traffic | 0.529 | 0.706 | 0.953 |
| Fast forward | 1.687 | 4.571 | 5.138 |

### Transport checks

Both graphics profiles produced the same 12 gameplay records. Arif drove and parked the sedan, bargained a Tk 75 rickshaw quote down to Tk 63, left the ride early and paid Tk 10 to board a public bus. He stepped off with Tk 2,427 of the original Tk 2,500. The replay places him at the bus stop for the boarding test.

A paused close-up initially showed the passenger standing through the hood. The animation graph now completes its transition for characters appearing already aboard. The packaged test checks pelvis and ankle positions against the bench and footboard. Native checks cover wheel contact and rotation, seats, brake and turn signals, and entry and exit from both sides of a full bus. Only the door beside the passenger moves.

The city checks passed at 201 spawns, 450 apartment entrances and both approaches to all 300 Local guide doors. Both native camera modes verified the Tk 20 tea purchase, remaining stock, wallet and parked sedan after reload in all four conditions. The continuous [full-day playtest](../ROADMAP.md#first-playable-milestone) is still open.

## G5 performance pass

The original G5 package and the revised build used the same city archive, 1440 × 900 display and 16 GiB M4. G4 was available as frame logs only. The comparison below measures the G5 changes together.

### Night driving

On the original High night drive, Unreal reported a median of 7.15 ms on the game thread, 25.48 ms on the render thread and 25.59 ms on the GPU. Shadow depth was the largest GPU pass. Up to twelve street and shop lights now share a limit of two shadow maps on M4 and four on High. The shadows fade as the nearest lights change. The sun, vehicle beams, contact shadows and render scales are unchanged.

The renderer also updates moving instances without rebuilding their scene proxies. It can release the packaged terrain texture’s 64 MiB upload buffer and prepares shared café props during the walk downstairs.

These paired runs had profiling **off**. M4 ran the original package first and High ran the revised package first. All 3,164 frame records matched outside timing and memory.

| Profile | Build | Route median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Tea shop entry ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Original | 20.00 | 34.87 | 47.08 | 36 | 69.79 | 4,015 |
| M4 | Revised | 15.93 | 22.20 | 26.11 | 7 | 11.85 | 3,799 |
| High | Original | 27.53 | 33.87 | 36.66 | 8 | 74.78 | 3,928 |
| High | Revised | 23.82 | 31.27 | 32.45 | 8 | 50.61 | 3,850 |

### Revised Road 5 results

The night pair above started the full eight-run test. All eight runs met the [budgets](#provisional-budgets-for-the-next-graphics-pass). All 13,046 frame records matched the original G5 route outside timing and memory, including all [48 checkpoints](g3-checkpoints.csv).

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 | Night | 15.93 | 22.20 | 26.11 | 7 | 3,799 |
| High | Night | 23.82 | 31.27 | 32.45 | 8 | 3,850 |
| M4 | Daylight | 14.19 | 17.56 | 16.31 | 1 | 3,324 |
| High | Daylight | 19.84 | 25.03 | 22.99 | 7 | 3,844 |
| M4 | Sunset | 16.72 | 23.68 | 25.87 | 4 | 3,791 |
| High | Sunset | 24.67 | 32.87 | 36.02 | 15 | 3,866 |
| M4 | Monsoon | 16.71 | 29.07 | 31.20 | 8 | 3,266 |
| High | Monsoon | 32.17 | 41.63 | 41.47 | 17 | 3,945 |
| M4 | Monsoon repeat | 14.59 | 23.96 | 27.00 | 5 | 3,255 |
| High | Monsoon repeat | 31.04 | **54.69** | 49.96 | 135 | 4,015 |

Of the 67 intervals over 50 ms in the first eight runs, 23 occurred while driving and 23 on the walk home. None occurred at the corner. The longest was 128.20 ms at frame 1341 on High in rain. The first tea-shop frame took 8.71–22.08 ms in seven runs and 50.61 ms on High at night.

Both monsoon repeats matched the first pass outside timing and memory. M4 passed. High missed the 50 ms route limit. The walk home accounted for 97 of its 135 slow frames, including a 330.42 ms stall at frame 1648. Driving finished only 0.04 ms inside its limit. All ten runs stayed below 4,096 MiB.

Both [transport galleries](../Unreal/README.md#g5-transport) passed the passenger seating check and reproduced the original twelve gameplay records, including fares and boarding. The native route still restored the parked car, wallet and tea stock in all four conditions with both cameras.

### Profiling notes

Use [`--gpu-stats`](../Unreal/README.md#road-5-graphics-baseline) for diagnosis. The following table shows median GPU time spent drawing shadow depth, in milliseconds. Each pair reads original → revised.

| Profile | Corner | Drive | Walk home |
| --- | ---: | ---: | ---: |
| M4 night | 9.19 → 4.99 | 9.44 → 6.29 | 9.62 → 4.97 |
| High night | 8.46 → 7.05 | 9.30 → 8.95 | 8.65 → 6.88 |

Background load varied. With profiling on, the night drive’s wall-clock 95th percentile rose from 48.27 to 48.29 ms on M4 and from 62.53 to 67.25 ms on High. Even in the apartment with no traffic, median High GPU time rose from 11.90 to 17.52 ms. Use repeated runs for overall speed comparisons.

High in rain also needs attention. On the revised drive the game thread took 26.46 ms, the render thread 36.54 ms and the GPU 36.69 ms at the median. The base pass and velocity pass together cost more than the shadows. Measure the mirrored wet-road view separately before adding weather effects.

### Background load

We ran the same revised package twice more with profiling off. Both sessions covered all eight Road 5 runs and both monsoon repeats. All 16,622 frame records matched outside timing and memory, including 15,972 timed frames per session. Other jobs continued running and their activity eased during the first High monsoon repeat.

| Session | Mean background CPU | Runs within budget | Frames over 50 ms | High monsoon 95th ms | High repeat 95th ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Busy | 46.3% | 0/10 | 7,101 | 272.48 | 78.02 | 4,052 |
| Quieter | 18.6% | 10/10 | 33 | 36.64 | 39.44 | 3,937 |

Background CPU estimates exclude the game and monitoring commands. Each run contributes equally to the mean, expressed as a share of total CPU capacity. The results suggest that other work on the Mac contributed to slow frames. We did not isolate individual processes or measure competing GPU activity. The quieter session provides the baseline for future comparisons. Its M4 night run needed one retry after a Mac startup crash.

## G6 streets and weather

The [packaged galleries](../Unreal/README.md#g6-streets-and-weather) captured 46 views each on M4 and High at 1440 × 900. Both reproduced all 28 [district records](g4-districts.csv), including the camera, time, rain and vehicle count. At Sadarghat the monsoon sample reached 0.97 rain and 1.00 puddles on both profiles. The [street views](art-direction.md#g6-in-the-game) show the dry road and flooded gutters with the HUD visible.

The native Road 5 route passed in daylight, at sunset, at night and in heavy rain with both cameras. All eight runs restored the parked sedan and the Tk 20 tea purchase. The city checks covered 201 spawns, 450 apartment entrances and both approaches to all 300 Local guide doors. Across the spawns the renderer selected 10,879,404 street scenery triangles out of 44,976,282 at full detail.

**Packaged performance remains unverified.** Two M4 night attempts exceeded the replay's 300-second timeout. On the retry, the game used 3.38% of total CPU capacity and other activity used an estimated 61.96%. Neither run produced a complete frame log. The [G5 quieter session](#background-load) remains the comparison point for all eight runs and both monsoon repeats. The native checks do not measure Metal frame times or packaged peak memory.

## G7 interiors and food

The [packaged galleries](../Unreal/README.md#g7-interiors-and-food) produced 32 frames per profile at 1440 × 900. All 24 room and tabletop camera records matched between M4 and High. The other eight frames follow the same restaurant order, grocery purchases, pantry and cooking actions. The [screenshots](art-direction.md#g7-in-the-game) include the game HUD and the seated view.

The native route passed all four conditions with both cameras. All eight runs paid Tk 20 for tea and restored the purchase and parked sedan. Separate checks covered the 48 furnishing combinations, walking routes to all six home activities, 450 apartment entrances, 600 approaches to Local guide doors and 201 street spawns.

| Road 5 handoff | Inside the same tea house |
| --- | --- |
| [![Seller and customer holding the flowered saucer on the pavement](g7-handoff.jpg)](g7-handoff.jpg) | [![The clerk reaches across the indoor counter to serve the player](g7-counter.jpg)](g7-counter.jpg) |

### G7 Road 5 measurements

Both profiles completed the four [packaged replays](../Unreal/README.md#shoulder-camera-playtest) on the 16 GiB Apple M4. Outside timing and memory, all 13,046 frame records matched the [quieter G5 session](#background-load), including the [48 checkpoints](g3-checkpoints.csv). The table uses the [same timing exclusions](#measurement-method) and shows background CPU as a percentage of the whole machine, excluding the game.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 31.35 | 96.99 | 72.97 | 254 | 4,177 | 48.18% |
| High | Daylight | 25.56 | 58.76 | 61.16 | 140 | 3,747 | 29.42% |
| M4 | Sunset | 14.17 | 23.71 | 18.40 | 13 | 3,138 | 9.41% |
| High | Sunset | 20.73 | 26.22 | 27.08 | 0 | 3,716 | 4.02% |
| M4 | Night | 13.44 | 16.50 | 17.12 | 0 | 3,139 | 3.17% |
| High | Night | 20.38 | 24.82 | 25.66 | 0 | 3,696 | 3.73% |
| M4 | Monsoon | 12.70 | 17.70 | 19.81 | 0 | 3,126 | 2.59% |
| High | Monsoon | 26.34 | 32.27 | 34.34 | 0 | 3,793 | 8.55% |
| M4 | Monsoon repeat | 12.29 | 17.53 | 20.90 | 0 | 3,123 | 2.11% |
| High | Monsoon repeat | 25.25 | 30.35 | 31.52 | 1 | 3,795 | 2.73% |
| M4 | Daylight repeat | 11.48 | 13.43 | 12.79 | 0 | 3,140 | 6.50% |
| High | Daylight repeat | 16.37 | 18.46 | 17.81 | 0 | 3,698 | 2.40% |

**Ten of twelve runs met the [budgets](#provisional-budgets-for-the-next-graphics-pass).** Both initial daylight runs exceeded the 95th percentile limits for the route and the drive. M4 also exceeded the median and 4,096 MiB memory limits. The daylight repeats used the same package and matched the first runs frame for frame outside timing and memory. Both passed under lighter background load. These runs cannot isolate the effect of competing workloads.

On High, the two monsoon runs measured 32.27 and 30.35 ms at the 95th percentile, compared with 36.64 and 39.44 ms in the quieter G5 session. The monsoon repeats ran immediately after the eight primary runs. The daylight repeats followed them.

## G8 animation

| Apartment stairs | Shital Tea House |
| --- | --- |
| [![Looking down the stairs towards the street gate](g8-shoulder-stairs.jpg)](g8-shoulder-stairs.jpg) | [![The player watches the tea seller and customer share the saucer](g8-shoulder-handoff.jpg)](g8-shoulder-handoff.jpg) |

These are the regular shoulder views on High in daylight. The [animation gallery](art-direction.md#g8-in-the-game) uses a side view to show the feet and a close-up to show both hands. The [packaged replay](../Unreal/README.md#g8-animation) produced the same 15 shot records and 128 measurements on M4 and High. Neither run wrote a save.

| Motion | What the game measured on each profile |
| --- | --- |
| Walk | The pelvis rose and fell 4.23 cm across 22 samples on the landing. |
| Stairs | The distance from the planted sole to its tread target rounded to 0.000 cm in all 60 samples. |
| Tea | Across six samples from 1.00 to 1.25 seconds, both palms faced up and the larger error at the saucer was 0.006 cm. |
| Rickshaw | The passenger's pelvis stayed at 58.8 cm and the left ankle at 11.53 cm in local rig coordinates across 40 frames. |

The native tests also checked climbing, descending, stopping, walking diagonally, boarding from either side and taking turns over dinner. The Road 5 route passed in all four conditions with both cameras. Each run spent Tk 20 on tea and restored the purchase and parked sedan from a new save. Both solo and household saves use `DhakaNative10`. The loader rejects versions 1–9, incomplete records and trailing data before changing the live household.

### G8 Road 5 measurements

Both profiles finished all four [shoulder replays](../Unreal/README.md#shoulder-camera-playtest) at 1440 × 900 on the 16 GiB Apple M4. All 48 [checkpoints](g3-checkpoints.csv) per profile matched G7. Across 13,046 frames, the only differences outside timing and memory were camera positions on three sunset frames per profile. At the corner the camera pulled in one frame earlier, at frame 569. The other two differences were at most 0.000015 scene units on frames 570 and 573.

The first High night launch crashed before writing a game log. The Mac report showed `FLLMTracker::PopTag` on the main thread during AppKit startup, as in [G3](#g3-characters). The same package completed on relaunch. The table covers completed runs and uses the [original timing exclusions](#measurement-method).

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 11.06 | 13.40 | 13.24 | 0 | 3,151 | 11.99% |
| High | Daylight | 15.90 | 19.12 | 21.93 | 10 | 3,704 | 29.74% |
| M4 | Sunset | 13.48 | 41.44 | 51.48 | 26 | 3,156 | 40.69% |
| High | Sunset | 53.57 | 190.22 | 150.59 | 841 | 3,884 | 57.95% |
| M4 | Night | 54.31 | 491.23 | 556.06 | 824 | 3,776 | 59.67% |
| High | Night | 62.21 | 332.79 | 296.39 | 1,020 | 3,857 | 56.64% |
| M4 | Monsoon | 45.40 | 340.38 | 489.89 | 776 | 3,648 | 56.15% |
| High | Monsoon | 30.35 | 40.21 | 39.74 | 26 | 3,809 | 26.23% |
| M4 | Sunset repeat | 14.44 | 19.47 | 19.40 | 1 | 3,145 | 20.19% |
| High | Sunset repeat | 22.19 | 29.14 | 30.27 | 0 | 3,729 | 19.35% |
| M4 | Night repeat | 14.40 | 18.13 | 18.73 | 0 | 3,145 | 11.64% |
| High | Night repeat | 21.52 | 26.47 | 27.47 | 3 | 3,709 | 13.88% |
| M4 | Monsoon repeat | 13.17 | 22.07 | 23.41 | 0 | 3,124 | 13.07% |
| High | Monsoon repeat | 28.17 | 35.04 | 36.31 | 3 | 3,800 | 15.57% |

**Three of the first eight runs and all six repeats met the [budgets](#provisional-budgets-for-the-next-graphics-pass).** All 14 stayed below 4,096 MiB. Both sunset runs, both night runs and M4 in rain exceeded the route and driving limits on the first pass. The longest stall was 1,353.70 ms while driving on M4 at night.

We repeated sunset, night and rain on the same package after the Python tests finished. All 9,892 repeat records matched the first pass outside timing and memory. Background CPU fell from 40.69–59.67% on the five missed runs to 11.64–20.19% on their repeats. Other workloads varied, so the measurements cannot isolate the cost of animation. Seven intervals still exceeded 50 ms across the six repeats, including a 409.76 ms stall on the walk home at frame 1486 on High at night.

## G9 interface

The [interface replay](../Unreal/README.md#g9-interface) captured 32 views on each profile at 1440 × 900. All eight launches completed on the first attempt. The 408 × 694 pixel region starting at (977, 128) matched pixel for pixel between M4 and High on the launcher, the eight apps that open inside the phone and the Banasree guide. Camera uses a separate control bar. The region excludes the phone frame and the 3D background.

At Natun Bazaar, check the rice at Tk 175 and chicken at Tk 210. The bag shows both items and Tk 1,785 remaining from the Tk 2,170 available after dinner. At the stove, both move to the pantry and morog polao becomes available. The native tests selected all 150 home pins, clicked all nine apps and restored tea and the parked sedan in all eight Road 5 runs with the original and shoulder cameras.

The following [shoulder replays](../Unreal/README.md#shoulder-camera-playtest) hide the HUD. They check the rest of the game on the same 16 GiB M4. They cannot measure the cost of drawing a phone or menu.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 10.78 | 13.44 | 13.00 | 1 | 3,685 | 8.57% |
| High | Daylight | 14.87 | 16.74 | 16.61 | 0 | 3,714 | 12.07% |
| M4 | Sunset | 12.37 | 15.59 | 16.11 | 0 | 3,693 | 10.92% |
| High | Sunset | 18.61 | 23.34 | 24.09 | 0 | 3,735 | 10.52% |
| M4 | Night | 12.33 | 14.90 | 15.54 | 0 | 3,678 | 11.11% |
| High | Night | 18.24 | 22.13 | 22.81 | 0 | 3,710 | 9.09% |
| M4 | Monsoon | 10.87 | 16.38 | 17.52 | 0 | 3,625 | 4.36% |
| High | Monsoon | 22.81 | 28.36 | 32.03 | 0 | 3,805 | 5.13% |

**All eight runs met the [timing and memory budgets](#provisional-budgets-for-the-next-graphics-pass).** All 13,046 frame records matched G8 after excluding time per frame and peak memory. The only measured interval over 50 ms was 60.68 ms on frame 1564 of M4 daylight, after returning home. Peak memory on M4 daylight reached 3,685 MiB during the final frames, up from 3,151 MiB in G8. The sample through the return walk peaked at 3,166 MiB. Keep watching memory at the end of the replay and startup reliability under heavier load.

## G10 citywide polish

The native suite checked traffic and scenery at all 201 spawns and found meshes for all three detail levels at 175,677 tree sites and 247,547 buildings. All 600 approaches to the 300 Local guide entrances resolved the intended shop. Both people at every counter stood on level, walkable ground clear of fixed obstacles. Of those exchanges, 232 were on raised paving. At 69 entrances the lanterns needed less drop to clear the people underneath.

The dry and rainy movement samples covered Banasree, Gulshan, Hatirjheel and Old Dhaka. Each started with a short walk from the district pin and a separate drive from a nearby kerb. On Road 5, native replays with both camera modes restored the Tk 20 purchase and parked car in all four conditions.

A fresh game instance reopened the solo save after dinner and checked the restaurant, receipt, contact, pantry, wallet and car position. A separate household reload checked the bag, savings, contact and remaining shop stock.

The [gallery](art-direction.md#g10-in-the-game) covers 300 counters and another 150 tea views from the opposite shoulder. Both graphics profiles matched on all [450 camera records](g10-counters.csv), including the minute, rain, traffic count and both shop characters. All six game launches completed on the first attempt. These shots have the HUD visible.

At Armanitola (`Tea-054`) and Postogola (`Tea-061`), the native test checks the lines from each shoulder to both people and the cup against fixed obstacles and pavement walkers. Both faces and the handoff were clear in all eight packaged shots. Sightlines still depend on where the player stands. For example, a pole crosses the standard view at Gandaria (`Tea-013`) and Merul Badda (`Tea-103`). The opposite shoulder clears both. A passing rickshaw can temporarily hide the exchange at Chawkbazar.

### Ordinary day

The [native replay](../Unreal/Tests/Day.cpp) starts two new solo games. The first uses the default date and the second starts 58 days later during the monsoon. Both run continuously from 08:00 through the next morning. The player showers, changes to Jade, cooks breakfast, takes the lift, opens the gate and buys milk tea at the left table in Banasree. The purchase reduces stock by one. After exchanging numbers the player drives to Hatirjheel, receives a message on the way, parks and continues along the lake on foot.

| Checkpoint | Dry | Monsoon |
| --- | --- | --- |
| Tea companion | Sajid Sarker | Shila Bose |
| Sedan journey | 10:26–10:56, 30 min | 10:26–11:07, 41 min |
| From the lake to Rampura | Rickshaw, Tk 95 | On foot, no direct ride offered |
| Player at Hotel Neelima | 12:47 | 12:57 |
| Guest at the left table | 18:35 | 18:00 |
| Paid for two egg fried rice meals | Tk 230 | Tk 230 |
| Rice and chicken stored at home | Tk 385 | Tk 385 |
| Wallet after reloading at 06:00 | **Tk 862** | **Tk 957** |

The player pins Rampura at 12:15 and books Hotel Neelima through Messages. The closest restaurant the game offers for that pin is about 1 km away, nearer the Moghbazar district centre. Both trips go through Rampura and cover the last stretch on foot. The player uses **Wait for dinner** at the table. The two dates have different guest schedules.

Both runs started with Tk 2,500 and paid Tk 20 for tea and Tk 908 in overnight bills. The fare accounts for the Tk 95 difference. The player walked back to Banasree, bought groceries at Natun Bazaar, climbed the stairs to the same flat and emptied the bag into the pantry. Sleep ran from 23:00 to 06:00. A fresh game loaded the save and verified the address, outfit, wallet, ingredients, empty bag, parked sedan, exchanged number, relationship, dinner receipt, arrival times and next design practice.

A separate character, Farah in Adabar, met Tithi Khan, chose **Not tonight**, returned to the home gate and reopened the contact that evening. No dinner or shared visit was recorded.

### Packaged performance

The [Road 5 shoulder replays](../Unreal/README.md#shoulder-camera-playtest) ran separately with the HUD hidden on the same 16 GiB M4 at 1440 × 900. M4 used 75% scene resolution and High used 100%. The first eight runs used no added workload. The next eight kept three compression threads active across launches. The [budgets](#provisional-budgets-for-the-next-graphics-pass) apply to the quieter session. The loaded session checks startup reliability and sensitivity to other CPU work.

**All 16 runs met the timing and memory limits.** Every launch completed on the first attempt. Each pair below gives **no added load / three workers**. Estimated background CPU averaged 6.06% and 34.38% of the machine respectively. Each session had 13,046 frame records, including 12,526 timed intervals. All fields except frame time and peak memory matched G9 and each other.

| Profile | Condition | Median ms | 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 11.62 / 14.14 | 14.06 / 22.41 | 13.00 / 20.38 | 0 / 0 | 3,674 / 3,721 | 8.01% / 34.66% |
| High | Daylight | 16.54 / 17.42 | 18.91 / 23.21 | 18.69 / 20.87 | 0 / 1 | 3,711 / 3,728 | 6.92% / 34.04% |
| M4 | Sunset | 13.80 / 15.85 | 17.18 / 20.61 | 18.20 / 20.80 | 0 / 0 | 3,664 / 3,716 | 4.51% / 31.77% |
| High | Sunset | 21.30 / 21.33 | 26.38 / 29.24 | 27.65 / 28.59 | 0 / 4 | 3,729 / 3,742 | 4.83% / 33.96% |
| M4 | Night | 14.24 / 16.24 | 16.89 / 23.71 | 17.49 / 23.49 | 0 / 0 | 3,661 / 3,705 | 6.41% / 33.93% |
| High | Night | 21.18 / 21.45 | 25.12 / 32.38 | 26.48 / 34.23 | 1 / 3 | 3,713 / 3,788 | 4.71% / 36.05% |
| M4 | Monsoon | 12.96 / 16.60 | 20.25 / 28.09 | 22.83 / 30.05 | 0 / 0 | 3,625 / 3,637 | 7.38% / 35.72% |
| High | Monsoon | 27.22 / 30.04 | 32.60 / 42.23 | 36.04 / 42.86 | 0 / 14 | 3,808 / 3,781 | 5.71% / 34.94% |

One interval exceeded 50 ms without added load. Frame 614 at the corner on High at night took 50.98 ms and measured 26.16 ms on the loaded repeat. All 22 intervals above 50 ms under load were on High. Fourteen occurred in monsoon rain, including the longest interval of 69.80 ms on the walk to tea at frame 367. Peak memory across both sessions was 3,808 MiB.

The earlier Mac startup failure did not recur in these 16 launches. This sample covers one machine and a controlled CPU workload. Keep checking startup and High monsoon stalls on future builds, especially with competing GPU work or the heavier load seen in G8.

### High monsoon under load

The [loaded replay](../Unreal/README.md#road-5-graphics-baseline) still uses High at 1440 × 900 and 100% scene resolution with three compression workers. It keeps the rain, umbrellas, puddles, mirrored street view, screen-space reflections and three shadow cascades.

Two costs overlapped on Road 5. The outdoor crowd often included 113 animated people. Distant figures now use a second mesh generated from the same curves, averaging 2,920 triangles per design versus 24,635 up close. When the view turns into the driver’s seat, 91 people enter or change outfits in a single frame. The game reuses matching outfits first and avoids resetting the same animation twice. The queue for the walk downstairs now includes umbrellas, compact street meshes and the ceramic shop vase.

The other cost came from [walking around puddles](../Unreal/Source/DhakaLife/Navigation.cpp) and [looking for shelter](../Unreal/Source/DhakaLife/Residents.cpp). A walk to an awning can take 23 substeps. Each substep ran two collision passes that rebuilt the same obstacles. Both passes now reuse the footprints for each block. Nearby background walkers share the lists during a single crowd draw. The next frame reads live traffic again. A native comparison matched all 154,194 character records byte for byte across the replay, including frame, design, actor identity, position and orientation.

In separate runs with Unreal profiling enabled, median GPU time on the drive fell from 27.19 to 18.25 ms. The base pass fell from 6.75 to 3.27 ms, shadow depth from 6.68 to 4.44 ms and motion vectors from 4.18 to 1.88 ms. The rebuilt game recorded one 56.94 ms interval at frame 1774 as the CSV profiler stopped and wrote its file. The budget runs below use profiling off.

Three fresh runs per build yielded 5,169 timed intervals per build. Every run reproduced all 1,788 G10 frame records outside timing and memory. The table pools the timed intervals from each set of three. Estimated background CPU averaged 36.55% before and 34.86% after.

| High in monsoon rain | Median ms | 95th ms | Drive median ms | Drive 95th ms | Worst ms | Over 50 ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Before | 24.55 | 29.76 | 27.62 | 30.14 | 85.35 | 5 | 3,898 |
| After | 18.24 | 28.85 | 19.71 | 29.86 | 57.50 | 3 | 3,785 |

The driver transition at frame 974 took 18.90, 18.98 and 21.59 ms after the changes. All 1,650 timed driving intervals stayed below 50 ms. The three remaining spikes were 53.02 ms at the street gate, 50.08 ms entering the restaurant and 57.50 ms on the return walk. The route's 95th percentile ranged from 19.86 to 31.17 ms across the three runs. The earlier G10 run with 14 stalls was slower than any of the fresh baselines, so the size of the gain depends on the session.

The High animation replay passed 60 planted-foot samples, six shared grips and 40 seated frames. The gate, driver and overhead views still show the umbrella crowd and wet street. The handoff retains the close-up faces and cup position.

A separate comparison against the original G10 gallery ran M4 and High back to back under the same three-worker load. Both completed without an interval over 50 ms. High measured 23.28 ms at the median, 32.20 ms at the 95th percentile and 46.21 ms at worst. M4 measured 10.58, 16.72 and 31.68 ms respectively. Both met the driving and memory limits.

## G11 building pilot

Look north just before Road 4/A. About 114 map metres east of Avenue 03, the exposed concrete frame rises through three partly bricked floors to an unfinished roof. The shop faces the next lane, so the bamboo scaffold runs along both elevations. These are fictional architectural choices for the game.

The lower storeys have more complete walls. On the top floor, individual bricks step down to open gaps between the columns. The diagonal braces change direction at the middle slab. Farther west, water marks run down the wall below sills and along the drainpipe. Small cracks lead out from patches of missing plaster.

| First G11 pass | Current view |
| --- | --- |
| [![Repeated brick panels](g11-initial-frame.jpg)](g11-initial-frame.jpg) | [![Stepped infill and an open work deck](g11-frame.jpg)](g11-frame.jpg) |
| [![Faint stains below the window grilles](g11-initial-plaster.jpg)](g11-initial-plaster.jpg) | [![Weathered plaster, chipped edges and a drainpipe](g11-plaster.jpg)](g11-plaster.jpg) |

| Street and roof details | |
| --- | --- |
| [![Bamboo braces and rough brick edges](g11-bamboo.jpg)](g11-bamboo.jpg) | [![Ladder, stacked bricks, tied reinforcement and blue shade](g11-deck.jpg)](g11-deck.jpg) |
| [![Planted balconies above the home gate](g11-garden.jpg)](g11-garden.jpg) | [![Satellite dish and water tank on the garden terrace](g11-terrace.jpg)](g11-terrace.jpg) |
| [![Laundry beside terracotta pots](g11-laundry.jpg)](g11-laundry.jpg) | [![Looking west past the scaffold toward the junction](g11-west.jpg)](g11-west.jpg) |
| [![Work site in monsoon rain](g11-rain.jpg)](g11-rain.jpg) | [![Damp marks under the windows in rain](g11-plaster-rain.jpg)](g11-plaster-rain.jpg) |

The [lot overrides](../Unreal/Data/City/world.json) change nine buildings. Two have weathered plaster, three use the existing Garden balconies, one is under construction and three keep their generated facades at different heights. All 2,633 Banasree sites retain their positions and footprints. During the pilot the other 149 districts kept their site and building hashes. The [citywide pass](#g11-citywide-buildings) later changed their upper floors.

The first height pass changed which apartments were eligible for character creation. Keeping the two nearby low buildings at their original heights preserves the three starter addresses. The [native replay](../Unreal/Tests/Banasree.cpp) now checks the first gate at 52.86 m east of the junction and 8.5 m north of the road centreline. It checks that the drive submits both new upper-floor meshes and that the six fitted roofs stay at the correct height at all three levels of detail.

Both native camera runs passed in daylight, sunset, night and rain, including the tea purchase, parking and reload. The [eight fixed views](../Unreal/README.md#g11-road-5-building-preview) were checked in daylight and rain using the High preset in the Mac editor at 1440 × 900.

### G11 packaged performance

The Mac Development build ran the [Road 5 shoulder replay](../Unreal/README.md#shoulder-camera-playtest) on a 16 GiB Apple M4 at 1440 × 900. M4 rendered at 75% scene resolution and High at 100%. Each launch used an isolated save directory with the HUD, sound and VSync off. The runs used no added CPU workload.

**All eight runs met the [timing and memory budgets](#provisional-budgets-for-the-next-graphics-pass) on the first attempt.** High in monsoon rain had the highest driving 95th percentile at 21.22 ms against a 50 ms limit. It also used the most memory, leaving 295 MiB below the 4,096 MiB limit.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.46 | 10.38 | 10.09 | 1 | 3,746 | 12.14% |
| High | Daylight | 12.67 | 14.68 | 14.38 | 0 | 3,725 | 5.77% |
| M4 | Sunset | 10.00 | 12.11 | 12.61 | 0 | 3,689 | 5.98% |
| High | Sunset | 15.97 | 18.60 | 19.52 | 0 | 3,740 | 5.08% |
| M4 | Night | 9.73 | 11.70 | 11.95 | 0 | 3,682 | 6.88% |
| High | Night | 15.70 | 17.91 | 18.45 | 0 | 3,721 | 5.30% |
| M4 | Monsoon | 8.39 | 10.04 | 10.12 | 0 | 3,723 | 6.23% |
| High | Monsoon | 18.14 | 20.70 | 21.22 | 0 | 3,801 | 5.61% |

All 13,046 frame records matched the G10 runs without added load except for frame time and peak memory. Of 12,526 measured intervals, 3,224 were driving. None of the driving intervals exceeded 50 ms. Estimated background CPU averaged 6.62% across the eight runs.

The only interval above 50 ms occurred in the apartment on M4 daylight. Frame 143 took 67.10 ms. A separate repeat measured 10.51 ms at that frame and 19.03 ms at worst. The repeat also passed, with an 8.74 ms median, 10.55 ms route 95th percentile, 10.11 ms driving 95th percentile and 3,690 MiB peak memory. The table retains the first run.

To repeat the check, run `./build-mac.sh --package` and then `python3 capture-g1.py --shoulders` from `Unreal`. The capture script prints the folder containing the comparison page, summary and frame logs.

## G11 citywide buildings

The [district mix](../Unreal/README.md#modular-buildings) now assigns unfinished frames, weathered plaster and planted balconies outside Banasree. The eight profiles favour different features. In Old Dhaka, 15 of 86 buildings have weathered plaster. In Gulshan, 81 of 611 have a planted terrace with a water tank and dish. Keraniganj has 105 unfinished frames. These are fictional choices for the game.

The [building preview](../Unreal/README.md#g11-road-5-building-preview) visits the following four locations after Road 5. These Mac editor captures use High at 1440 × 900.

| Location | Daylight | Monsoon |
| --- | --- | --- |
| Old Dhaka · painted rings, rectangles and zigzags on the rear grilles | [![Painted ironwork on cracked plaster](g11-olddhaka.jpg)](g11-olddhaka.jpg) | [![Rear grilles in the rain](g11-olddhaka-rain.jpg)](g11-olddhaka-rain.jpg) |
| Gulshan · narrower upper floors above the planted balconies | [![Gulshan tower with a stepped terrace](g11-gulshan.jpg)](g11-gulshan.jpg) | [![Balconies under monsoon skies](g11-gulshan-rain.jpg)](g11-gulshan-rain.jpg) |
| Hatirjheel · a terrace overlooking the lake | [![A water tank and dish against the lake](g11-hatirjheel.jpg)](g11-hatirjheel.jpg) | [![Rain over the two banks](g11-hatirjheel-rain.jpg)](g11-hatirjheel-rain.jpg) |
| Keraniganj · bamboo scaffolding over a working shop | [![Exposed frame between two finished buildings](g11-keraniganj.jpg)](g11-keraniganj.jpg) | [![Scaffold above a wet street](g11-keraniganj-rain.jpg)](g11-keraniganj-rain.jpg) |

### Citywide checks

Of 247,546 baked buildings, **25,847 have fitted roofs**. The baker counted 16,138 weathered facades, 7,059 planted terraces and 2,650 unfinished frames, including the six fitted roofs on Road 5. The runtime adds the Road 5 restaurant separately.

Compared with the pilot, 149 districts changed building plans. Banasree retained its hand-picked lots. All 150 site hashes matched, covering 506,174 sites. Every floor count and all 109,126 eligible residential sites matched too. The native suite checked the three levels of detail, 450 apartment entrances, 600 shop approaches and all 201 spawn points.

Both Road 5 cameras passed in daylight, sunset, night and rain. The dry and rainy full-day trips returned to the same Banasree gate and reloaded at 06:00. The trip to Hatirjheel took 30 game minutes in dry weather and 41 in rain.

### Road 5 after the citywide rollout

The Mac Development package repeated the [eight pilot runs](#g11-packaged-performance) on the same 16 GiB Apple M4 at 1440 × 900 with no added workload. The benchmark measures the original route in Banasree. The four new district views above are visual checks and have no timing data.

The first M4 night launch stopped after 0.44 seconds with an empty game log. The Mac crash report showed Unreal’s `FLLMTracker::PopTag` during an AppKit transaction, as in [G3](#g3-characters). The same build passed on relaunch. The table uses completed runs. The intermittent Mac startup crash remains open.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.59 | 9.31 | 9.02 | 0 | 3,694 | 9.87% |
| High | Daylight | 12.10 | 13.38 | 12.98 | 0 | 3,728 | 2.35% |
| M4 | Sunset | 9.61 | 10.94 | 11.41 | 0 | 3,692 | 2.25% |
| High | Sunset | 15.20 | 17.36 | 18.08 | 0 | 3,745 | 2.16% |
| M4 | Night | 9.47 | 10.66 | 10.89 | 0 | 3,689 | 9.31% |
| High | Night | 14.93 | 16.76 | 17.26 | 0 | 3,721 | 3.40% |
| M4 | Monsoon | 8.36 | 9.28 | 9.09 | 0 | 3,721 | 1.95% |
| High | Monsoon | 17.03 | 19.72 | 19.94 | 0 | 3,797 | 9.57% |

**All eight completed runs met the [budgets](#provisional-budgets-for-the-next-graphics-pass).** High in monsoon rain recorded the highest driving 95th percentile at 19.94 ms and the highest peak memory at 3,797 MiB. None of the 12,526 measured intervals exceeded 50 ms, including 3,224 while driving. All 13,046 frame records matched the pilot except for frame time and peak memory.

## G12 pavements and utilities

Walk out of the home gate on Road 5. Two rows of drain covers flank a grooved ramp at the kerb. Each row has three concrete lids set at slightly different heights and a slotted iron grate. Turn west to see the transformer. The first placement at the eastern pole disappeared into a tree crown, so the rack moved to the western end of the same 100 m span.

| Road 5 | Daylight | Monsoon |
| --- | --- | --- |
| Ramp at the home gate | [![Grooved wheel tracks at the kerb](g12-gate.jpg)](g12-gate.jpg) | [![Water along the kerb by the ramp](g12-gate-rain.jpg)](g12-gate-rain.jpg) |
| Precast lids and lifting slots | [![Uneven concrete slabs and an iron grille](g12-drain.jpg)](g12-drain.jpg) | [![Walking over the lids in rain](g12-drain-rain.jpg)](g12-drain-rain.jpg) |
| Transformer at the western pole | [![Braced shelf, cooling fins and insulators](g12-transformer.jpg)](g12-transformer.jpg) | [![Transformer above umbrellas](g12-transformer-rain.jpg)](g12-transformer-rain.jpg) |
| Tied service cables | [![Cable bundle below the high wires](g12-span.jpg)](g12-span.jpg) | [![Cables in front of the balconies](g12-span-rain.jpg)](g12-span-rain.jpg) |
| Fruit cart 95 m east of Avenue 03 | [![Fruit under a striped umbrella](g12-fruit.jpg)](g12-fruit.jpg) | [![Passing the fruit cart in rain](g12-fruit-rain.jpg)](g12-fruit-rain.jpg) |
| Delivery at the unfinished building | [![Bricks, bars and bags of cement](g12-supplies.jpg)](g12-supplies.jpg) | [![Pedestrians passing the delivery](g12-supplies-rain.jpg)](g12-supplies-rain.jpg) |

### Street edges across Dhaka

The [placement pass](../Unreal/Source/DhakaLife/Streetscape.cpp) fitted **22,883 rows of drain covers, 4,828 ramps and 6,071 transformers**. It found room for 81 more stacks of building supplies and eight more fruit carts, bringing the total to 6,065 fruit carts. These are fictional details. The shop addresses and utility pole positions stay the same.

The [preview](../Unreal/README.md#g12-pavements-and-utilities) uses the High preset at 1440 × 900 in the Mac editor. Each pair uses the same viewpoint and the street's usual pedestrians. Umbrellas sometimes obscure a cart or ramp.

| District | Daylight | Monsoon |
| --- | --- | --- |
| Old Dhaka | [![Transformer beside a row of shop signs](g12-olddhaka.jpg)](g12-olddhaka.jpg) | [![Old Dhaka pole and bundled wires in rain](g12-olddhaka-rain.jpg)](g12-olddhaka-rain.jpg) |
| Gulshan | [![Ramp below a residential grille](g12-gulshan.jpg)](g12-gulshan.jpg) | [![Umbrellas at the kerb](g12-gulshan-rain.jpg)](g12-gulshan-rain.jpg) |
| Hatirjheel | [![Covered drain opposite a bench](g12-hatirjheel.jpg)](g12-hatirjheel.jpg) | [![Water along the gutter by a bench](g12-hatirjheel-rain.jpg)](g12-hatirjheel-rain.jpg) |
| Keraniganj | [![Building supplies at the edge of a lane](g12-keraniganj.jpg)](g12-keraniganj.jpg) | [![Walking beside the bricks in rain](g12-keraniganj-rain.jpg)](g12-keraniganj-rain.jpg) |

[Native tests](../Unreal/Tests/Native.cpp) checked the height across every ramp and the paving beneath each row of lids. They checked 450 apartment entrances, 600 approaches to Local guide shops and all 201 spawn points. [Road 5](../Unreal/Tests/Banasree.cpp) passed both camera runs in all four conditions, including the Tk 20 tea purchase, parking and reload. The counter remained visible after switching shoulders in daylight and rain.

The [full-day trips](../Unreal/Tests/Day.cpp) took 30 game minutes to drive to Hatirjheel in dry weather and 41 in the monsoon. Both returned home, slept and reloaded at 06:00.

### G12 packaged performance

The Mac Development package ran the [shoulder replay](../Unreal/README.md#shoulder-camera-playtest) at 1440 × 900 on a 16 GiB Apple M4. Each run used an isolated save. The HUD, sound and VSync were off. The M4 daylight run overlapped the end of the native tests. The other seven ran after those tests finished.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.59 | 9.71 | 9.23 | 0 | 3,749 | 20.15% |
| High | Daylight | 12.20 | 13.52 | 13.05 | 0 | 3,727 | 3.49% |
| M4 | Sunset | 9.70 | 11.09 | 11.41 | 0 | 3,688 | 2.20% |
| High | Sunset | 15.31 | 17.49 | 18.08 | 0 | 3,744 | 2.15% |
| M4 | Night | 9.57 | 10.72 | 11.34 | 0 | 3,678 | 5.54% |
| High | Night | 15.40 | 17.31 | 17.75 | 0 | 3,722 | 4.27% |
| M4 | Monsoon | 8.47 | 12.17 | 9.25 | 0 | 3,718 | 1.98% |
| High | Monsoon | 17.74 | 23.09 | 22.93 | 6 | 3,805 | 8.53% |

All eight runs met the [budgets](#provisional-budgets-for-the-next-graphics-pass). High monsoon peaked at 3,805 MiB, leaving 291 MiB of headroom. Six of the 12,526 measured intervals exceeded 50 ms, all on the walk home in High monsoon. The longest took 135.78 ms at frame 1612. All 3,224 driving intervals stayed below 50 ms.

All 96 saved views matched the G11 camera and simulation checkpoints. Across all 13,046 frame records, the only differences outside timing and memory were camera positions on the return walk. Per profile, the camera moved differently in 31 daylight frames, 42 sunset frames and 60 monsoon frames. The night run matched throughout.

A native daylight replay with the brick stack moved away reproduced the G11 camera position at frame 1423. With the stack in place, a pedestrian passed closer to the lens and the camera arm shortened from 0.635 to 0.419 world units. The player stayed at the same position.

After adjusting the separate scaffold preview camera, the final package repeated High monsoon twice. Both runs reproduced all 1,788 recorded frames outside timing and memory. With three background compression workers, 17 intervals exceeded 50 ms, including six while driving. Without added load, the longest interval was 31.74 ms. Frame 1612 took 19.80 ms on that repeat. The cause of the first run's stalls remains open.

| High monsoon repeat | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Three workers | 21.81 | 35.26 | 34.67 | 17 | 3,786 | 41.81% |
| No added load | 18.39 | 20.82 | 21.09 | 0 | 3,783 | 6.80% |

## G13 shops and Bangla lettering

On Road 5, look above **শীতল চা ঘর** for the green canopy with nine cream stripes. Each stripe continues down the scalloped edge, so you can match it to the Local guide from below. The signs for milk tea and singara sit on the counters on either side of the entrance.

The [shop preview](../Unreal/README.md#g13-shops-and-bangla-lettering) follows ten fixed views in the Mac editor at 1440 × 900 on High. Eight appear below. The same camera positions show how passing umbrellas can briefly hide the tea canopy or pharmacy sign.

| Location | Daylight | Monsoon |
| --- | --- | --- |
| Banasree, Shital Tea House | [![Nine stripes over the tea house](g13-guide.jpg)](g13-guide.jpg) | [![Umbrellas by the tea counter](g13-guide-rain.jpg)](g13-guide-rain.jpg) |
| Old Dhaka, jeweller and sweet shop | [![Jewellery stands and sweet jars](g13-olddhaka.jpg)](g13-olddhaka.jpg) | [![Counter signs below the gallery](g13-olddhaka-rain.jpg)](g13-olddhaka-rain.jpg) |
| Hatirjheel, মামার টং | [![Biscuit jars under a corrugated roof](g13-tong.jpg)](g13-tong.jpg) | [![Tin roof and layered notices](g13-tong-rain.jpg)](g13-tong-rain.jpg) |
| Gulshan, সেবা ফার্মেসি | [![Medicine shelves with a lit cross](g13-pharmacy.jpg)](g13-pharmacy.jpg) | [![Umbrellas in front of the pharmacy](g13-pharmacy-rain.jpg)](g13-pharmacy-rain.jpg) |
| Gulshan, আলো কোচিং | [![Enrolment notice on the board](g13-coaching.jpg)](g13-coaching.jpg) | [![Coaching centre beside the lobby grille](g13-coaching-rain.jpg)](g13-coaching-rain.jpg) |
| Motijheel, চাকা ঘর | [![Bicycle display under a tin awning](g13-cycles.jpg)](g13-cycles.jpg) | [![Repair shop on a wet pavement](g13-cycles-rain.jpg)](g13-cycles-rain.jpg) |
| Banani, শিউলি ফুলঘর | [![Flowerpots and a pink valance](g13-flowers.jpg)](g13-flowers.jpg) | [![Notices on the florist’s shutter](g13-flowers-rain.jpg)](g13-flowers-rain.jpg) |
| Gulshan, রঙিন তাঁত | [![Saris above the patterned counter](g13-sari.jpg)](g13-sari.jpg) | [![Cloth under a green valance](g13-sari-rain.jpg)](g13-sari-rain.jpg) |

The [native survey](../Unreal/Tests/Native.cpp) found **17,964 inset shop windows** across 32 designs and **170,612 retail fronts** with paired counter displays. The windows are fictional street scenery. They fit inside the building footprint beside the main lobby. The existing shops retain their names, stock, customers and entrance points.

The survey checked 450 apartment entrances, 600 Local guide approaches and 201 spawn points. The [Road 5 replay](../Unreal/Tests/Banasree.cpp) passed both cameras in daylight, sunset, night and monsoon rain, including the Tk 20 tea purchase, parking and reload. In the [full-day test](../Unreal/Tests/Day.cpp), the drive to Hatirjheel took 30 game minutes in dry weather and 41 in rain. Both trips ended with a successful reload at 06:00.

### G13 packaged performance

The Mac Development package ran the [shoulder replay](../Unreal/README.md#shoulder-camera-playtest) at 1440 × 900 on a 16 GiB Apple M4. Each launch used an isolated save with the HUD, audio and VSync off. All eight runs met the [timing and memory budgets](#provisional-budgets-for-the-next-graphics-pass). M4 sunset peaked at 4,038 MiB, leaving 58 MiB of headroom.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.70 | 10.51 | 9.77 | 1 | 3,740 | 12.49% |
| High | Daylight | 12.91 | 14.82 | 14.30 | 0 | 3,798 | 6.04% |
| M4 | Sunset | 10.21 | 12.42 | 12.93 | 0 | 4,038 | 6.43% |
| High | Sunset | 16.65 | 19.73 | 20.86 | 0 | 3,811 | 5.45% |
| M4 | Night | 10.53 | 12.71 | 12.49 | 0 | 3,750 | 8.11% |
| High | Night | 17.13 | 19.57 | 20.39 | 0 | 3,795 | 11.23% |
| M4 | Monsoon | 9.37 | 13.81 | 14.89 | 0 | 4,027 | 5.17% |
| High | Monsoon | 19.97 | 23.07 | 23.69 | 0 | 3,864 | 7.12% |

All 96 camera checkpoints and all 13,046 frame records matched G12 outside timing and memory. One of the 12,526 measured intervals exceeded 50 ms. It took 170.60 ms at the apartment gate on frame 269 of M4 daylight. All 3,224 driving intervals stayed below 50 ms. A fresh M4 daylight run peaked at 4,029 MiB and its longest interval was 31.00 ms. The cause of the first pause remains open.

## G14 mixed traffic and parking

The [daylight preview](../Unreal/README.md#g14-mixed-traffic-and-parking) runs in the Mac editor on High at 1440 × 900. The generator fitted 124 stands with two hireable rickshaws each and 105 bays with two parked cars each. It checks both vehicle footprints and the walking strip beside them. On these streets, passing traffic keeps clear of the parked row even when the camera faces away.

| Banasree | Lalbagh | Gulshan |
| --- | --- | --- |
| [![Cars waiting along the kerb](g14-banasree.jpg)](g14-banasree.jpg) | [![A pair of hireable rickshaws](g14-lalbagh.jpg)](g14-lalbagh.jpg) | [![Two pupils in a school van at dismissal](g14-school.jpg)](g14-school.jpg) |

The Gulshan van follows a school route at the end of the pupil's scheduled stay. The driver stops for 32 simulated seconds and signals before leaving with two passengers. The sign and passengers are scenery. The resident keeps their own travel plan.

### Uttara queue

[Two rickshaws wait across the road](g14-stand.jpg) from the bus stop. The [controlled replay](../Unreal/Source/DhakaLife/TrafficPreview.h) starts a bus, a sedan and a motorcycle on the same corridor. The bus receives a stop request. The other drivers choose their own speed and position.

| 3 seconds | 5 seconds | 11 seconds |
| --- | --- | --- |
| [![The left bus door slides open](g14-boarding.jpg)](g14-boarding.jpg) | [![A motorcycle filters past the sedan](g14-filter.jpg)](g14-filter.jpg) | [![The bus pulls away beside the stand](g14-depart.jpg)](g14-depart.jpg) |

At 20 seconds all three drivers had passed the stop and were moving faster than 1 m/s. In the [packaged monsoon replay](g14-filter-rain.jpg), the rider waits behind the sedan at five seconds. All three vehicles pass the stop within 30 seconds in rain.

The [native traffic tests](../Unreal/Tests/Traffic.cpp) walk the pavement beside all 229 pairs of vehicles. In both dry weather and rain, a bus and motorcycle yield for 50 simulated seconds at a zebra crossing and clear the junction once the walker leaves. A separate check puts a parking bay beside the bus door and verifies that the driver moves the stop farther along the road.

### Access and replay checks

On the rainy walk from Hatirjheel, two opposing drivers held adjacent junctions and each waited for the other to move. The junctions were so close that both drivers had already passed the next stop line. After 40 simulated seconds of mutual waiting, straight traffic can now clear that short link in its own lane. Turning traffic still yields.

Both [full-day trips](../Unreal/Tests/Day.cpp) returned home and reloaded at 06:00. The drive to Hatirjheel took 30 game minutes in dry weather and 41 in rain. All eight native Road 5 runs restored the parked sedan and Tk 20 tea purchase. The city checks covered 201 spawns, 450 apartment entrances and 600 Local guide approaches.

The packaged apartment and street HUD showed the movement, home and driving prompts. The [G14 gallery](../Unreal/capture-g14.py) captured seven views on each profile in both daylight and monsoon runs. The separate 28-view district survey had two blocked cameras. Foliage fills the Mirpur close-up at frame 36, and a wall and planter obscure Banasree at frame 76. Use frame 46 for the street in both districts.

### G14 packaged performance

All eight [Road 5 shoulder replays](../Unreal/README.md#shoulder-camera-playtest) met the [timing and memory budgets](#provisional-budgets-for-the-next-graphics-pass). The Mac Development package ran at 1440 × 900 on a 16 GiB Apple M4 with isolated saves, HUD, audio and VSync off. M4 night peaked at 4,026 MiB, leaving 70 MiB of headroom.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.65 | 9.64 | 9.15 | 1 | 3,805 | 13.36% |
| High | Daylight | 12.50 | 14.09 | 13.68 | 0 | 3,798 | 11.71% |
| M4 | Sunset | 9.98 | 11.39 | 11.79 | 0 | 3,756 | 11.34% |
| High | Sunset | 15.62 | 17.90 | 18.56 | 0 | 3,809 | 11.59% |
| M4 | Night | 9.63 | 10.79 | 10.96 | 0 | 4,026 | 7.63% |
| High | Night | 15.29 | 16.93 | 17.41 | 0 | 3,794 | 3.07% |
| M4 | Monsoon | 8.39 | 9.40 | 9.20 | 0 | 3,785 | 3.33% |
| High | Monsoon | 17.15 | 19.79 | 20.02 | 0 | 3,875 | 2.19% |

All 96 camera views matched [G13](#g13-packaged-performance) in position and orientation. Across 13,046 frame records, the only differences outside timing and memory were vehicle counts and how many vehicles were moving. Eight night checkpoints changed their moving count, four on each profile. Route and driving 95th percentiles fell in all eight runs, though traffic and background CPU load also varied.

One of 12,526 measured intervals exceeded 50 ms. Frame 106 inside the apartment took 75.26 ms on M4 daylight. All 3,224 driving intervals stayed below 50 ms. A fresh M4 daylight run peaked at 4,029 MiB and the longest interval was 25.85 ms. The cause of the pause remains open.

With three extra CPU workers, High monsoon averaged 32.06% background CPU and peaked at 3,858 MiB. The route and drive 95th percentiles were 22.34 and 22.25 ms. The longest interval was 33.33 ms. Both repeats matched their original G14 frame records outside timing and memory.

## G15 neighbourhood identity

[Try the eight streets without the HUD](g15.html) before opening the comparison below. The playtest shuffles the pictures and withholds feedback until all eight answers are in. For a first attempt, record the total and which areas the player confused. Repeat attempts use the same images. The captures and scoring have been checked, but there are no human recognition results yet.

<details>
<summary>Show locations and street details</summary>

| Neighbourhood | Daylight | Monsoon |
| --- | --- | --- |
| Banasree | [![Mango trees over Road 5 beside the tea house](g15-01.jpg)](g15-01.jpg) | [![Planted brick wall on the return past the apartments](g15-02.jpg)](g15-02.jpg) |
| Old Dhaka | [![A spice kiosk in front of a row of galleries](g15-04.jpg)](g15-04.jpg) | [![A rickshaw between shop signs and overhead cables](g15-03.jpg)](g15-03.jpg) |
| Gulshan | [![Glass towers and sun fins along the avenue](g15-05.jpg)](g15-05.jpg) | [![Clipped hedges on the outside of a divided street](g15-06.jpg)](g15-06.jpg) |
| Hatirjheel | [![A view across the water through open railings](g15-08.jpg)](g15-08.jpg) | [![Wave panels following the lakeside bend](g15-07.jpg)](g15-07.jpg) |

</details>

The [packaged replay](../Unreal/capture-g15.py) took all eight pictures in both conditions on M4 and High at 1440 × 900. Camera positions, directions and traffic counts matched between profiles. The daylight clock was 07:11 and the rainy clock was 15:09. The separate HUD check showed the apartment controls, home gate, conversation and driving prompts.

Across 150 neighbourhoods, the [native checks](../Unreal/Tests/Native.cpp) found 5,621 kiosks, 2,572 planted walls, 3,192 cloth racks, 1,850 hedge planters and 85 sections of lake railing. The first walk caught obstructions just beyond the ends of some displays. Reserving space for the player's collision radius cleared the approaches. Walks in both directions passed beside all 13,320 of these objects. The tests also covered 201 spawns, 450 apartment entrances and 600 Local guide approaches.

The four sample areas passed walking and driving checks in dry weather and rain. The two full-day trips reached Hatirjheel in 30 and 41 game minutes respectively and reloaded at home at 06:00. The eight native Road 5 runs restored the parked sedan and Tk 20 tea purchase.

### G15 packaged performance

All eight Road 5 shoulder runs met the [timing and memory budgets](#provisional-budgets-for-the-next-graphics-pass). The Mac Development package ran at 1440 × 900 on a 16 GiB Apple M4 with isolated saves, HUD, audio and VSync off. Use `python3 capture-g1.py --shoulders --output Saved/G15/citywide` in the Unreal directory with a fresh output path.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.74 | 10.64 | 10.21 | 0 | 3,754 | 9.60% |
| High | Daylight | 12.93 | 14.84 | 14.63 | 0 | 3,797 | 6.00% |
| M4 | Sunset | 10.18 | 12.42 | 12.74 | 0 | 3,762 | 5.38% |
| High | Sunset | 16.37 | 19.20 | 20.27 | 0 | 3,811 | 11.84% |
| M4 | Night | 10.00 | 12.04 | 12.36 | 0 | 3,752 | 8.05% |
| High | Night | 15.94 | 18.50 | 19.32 | 0 | 3,797 | 10.60% |
| M4 | Monsoon | 8.49 | 10.60 | 10.21 | 0 | 4,038 | 6.03% |
| High | Monsoon | 18.49 | 21.05 | 21.76 | 0 | 3,870 | 8.37% |

Compared with [G14](#g14-packaged-performance), the route 95th percentile rose by 0.75–1.57 ms and the driving 95th by 0.95–1.91 ms. Background CPU varied between runs. The longest of 12,526 measured intervals was 32.58 ms. M4 monsoon left 58 MiB of memory headroom.

All 96 checkpoints matched G14 outside timing and memory. Of 13,046 frame records, 48 differed only in camera position on the walk home. Each profile had eight changed daylight frames, five at night and eleven in rain. In a separate native daylight comparison, removing the planted wall on Road 5 changed the passing walkers and restored the earlier camera positions on frames 1484–1491. The player followed the same path.

With three extra CPU workers, both High monsoon repeats met the budgets and matched the standard run outside timing and memory. Each had one pause above 50 ms. The first took 56.52 ms at the counter on frame 499 and the second took 82.35 ms on the walk at frame 307. The cause remains open. The two route 95th percentiles were 24.81 and 22.78 ms, driving 95th percentiles were 26.49 and 22.71 ms and peak memory was 3,840 and 3,850 MiB. To repeat, add `--profile High --condition rain --cpu-workers 3` and choose a new output folder.

## G16 infrastructure and skyline

The [packaged replay](../Unreal/capture-g16.py) follows the metro above Agargaon and Farmgate, then drops to street level. The two trains on each section move with the game clock. Watch the red and green stripes pass behind a column, or pause and zoom out under the viaduct to check the camera.

| Agargaon in daylight | Farmgate in the monsoon |
| --- | --- |
| [![Four-car metro train on Begum Rokeya Sharani](g16-01.jpg)](g16-01.jpg) | [![Green cab and parallel rails above Kazi Nazrul Islam Avenue](g16-02.jpg)](g16-02.jpg) |

| Mohakhali flyover | Uttara footbridge | Malibag rail crossing |
| --- | --- | --- |
| [![Concrete girders over the junction](g16-03.jpg)](g16-03.jpg) | [![Covered footbridge over Sonargaon Janapath](g16-04.jpg)](g16-04.jpg) | [![Rails and an open gate beside Atish Depankar Road](g16-05.jpg)](g16-05.jpg) |

| Bangshal | Hatirjheel |
| --- | --- |
| [![A minaret above the shop roofs](g16-06.jpg)](g16-06.jpg) | [![Coral arches and hangers beside the water](g16-07.jpg)](g16-07.jpg) |

The game places 190 metro spans on three sections of two avenues and 148 flyover spans at Mohakhali, Tejgaon, Khilgaon and Jatrabari–Gulistan. They share 220 kerbside piers. Three footbridges have stairs on both sides. Two level crossings have raised gates. The water mask and bridge links determined where 40 arches could fit beside the pavement. The city bake found 502 low roofs close enough to mapped mosques for a minaret. These are approximate placements on generated buildings.

### G16 driving views

The free cameras below sit just above the right-hand driver’s eye height. The [native test](../Unreal/Tests/Skyline.cpp) drove the sedan both ways under a viaduct, a flyover and a footbridge, across the rails and over the water. It used the Road 5 windshield camera to sample the next 50 map metres from the right-hand seat and checked the line back to the chase camera against the new meshes’ bounds. The 20 daylight and monsoon passes and six more passes at wider zoom cleared the structures. The test isolates clearance by removing ambient road traffic. The packaged views keep traffic in place.

| Under the metro | Kurmitola Road |
| --- | --- |
| [![Wet lanes beneath the viaduct](g16-08.jpg)](g16-08.jpg) | [![The covered footbridge leaves both carriageways clear](g16-09.jpg)](g16-09.jpg) |
| **Rail Gate Road, Tongi** | **Modhubag Bridge** |
| [![Open gates beside a shop-lined street](g16-10.jpg)](g16-10.jpg) | [![View between the arches through monsoon rain](g16-11.jpg)](g16-11.jpg) |

M4 and High produced 44 views at 1440 × 900. Each profile used the same eleven cameras at 07:11 and again in rain at 15:09. Camera records, weather and traffic counts matched between profiles. The separate HUD check covered the apartment and street.

An early placement put a footbridge across the Mohakhali flyover. Another support narrowed the walking line beside a display. The fitter now checks for nearby raised roads and reserves the approaches to existing frontages. The citywide suite passed all 201 spawns, 450 apartment entrances and 600 Local guide approaches. The four sample neighbourhoods passed the walking and driving tests in both conditions. Both full-day trips reloaded at home at 06:00.

### G16 packaged performance

All eight Road 5 runs met the [timing and memory budgets](#provisional-budgets-for-the-next-graphics-pass). The Mac Development package ran at 1440 × 900 on a 16 GiB Apple M4 with isolated saves, HUD, audio and VSync off. These timings cover the standard Road 5 route. The skyline drives above test clearance separately.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.51 | 10.00 | 9.90 | 0 | 3,808 | 7.24% |
| High | Daylight | 12.43 | 14.40 | 13.83 | 0 | 3,800 | 5.98% |
| M4 | Sunset | 9.91 | 11.78 | 12.17 | 0 | 3,752 | 6.55% |
| High | Sunset | 15.59 | 18.07 | 19.08 | 0 | 3,813 | 4.57% |
| M4 | Night | 9.74 | 11.42 | 11.94 | 0 | 3,750 | 6.43% |
| High | Night | 15.67 | 17.84 | 18.64 | 0 | 3,797 | 4.94% |
| M4 | Monsoon | 8.71 | 12.32 | 10.74 | 0 | 3,795 | 4.34% |
| High | Monsoon | 18.67 | 21.55 | 22.09 | 0 | 3,871 | 5.94% |

All 96 checkpoints and 13,046 frame records matched [G15](#g15-packaged-performance) outside timing and memory. The longest of 12,526 measured intervals was 47.07 ms on High at night. The largest increase in route 95th percentile was 1.72 ms on M4 in the monsoon. Peak memory stayed at least 225 MiB below the 4 GiB budget.

With three extra CPU workers, High monsoon repeated the same camera and simulation records at 34.31% estimated background CPU. The route 95th percentile was 28.80 ms and the driving 95th was 30.32 ms. Peak memory was 3,864 MiB. The longest interval was 46.53 ms. This run met the budgets, though the pauses seen under load in G15 remain unexplained.

To compare against a local G15 capture, run `python3 capture-g1.py --shoulders --before Saved/G15/citywide --output Saved/G16/citywide` from the Unreal directory. For the loaded repeat use `python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --output Saved/G16/loaded`. Choose fresh output folders for subsequent runs.

## G17 everyday street life

Two pupils walk to school in Banasree. In Gulshan, office workers hurry past with ID cards around their necks. At an apartment entrance, a guard watches the street and waves when you approach. Later in the day, friends take turns talking and sipping tea. A bowler tosses a tennis ball underarm. It bounces once before the batter sends it back over the lane.

| Gulshan school bags at 07:40 | Banasree uniforms at 07:40 |
| --- | --- |
| [![Blue school bags with yellow flaps](g17-01.jpg)](g17-01.jpg) | [![Two pupils in matching shirts and ties](g17-02.jpg)](g17-02.jpg) |

| Office rush at 08:55 | Gatekeeper at 11:20 | Old Dhaka adda at 16:50 |
| --- | --- | --- |
| [![Office workers with ID cards under umbrellas in Gulshan](g17-03-rain.jpg)](g17-03-rain.jpg) | [![A guard in a peaked cap beside the gate](g17-05.jpg)](g17-05.jpg) | [![Friends talking over glasses of tea](g17-07.jpg)](g17-07.jpg) |

| Banasree at 16:10 | The same lane in the rain |
| --- | --- |
| [![Batter swinging beside the wicket](g17-09.jpg)](g17-09.jpg) | [![The pavement after the players pack up](g17-09-rain.jpg)](g17-09-rain.jpg) |
| **Hatirjheel at 18:10** | **The same walk in the rain** |
| [![A pair out for an evening walk near the amphitheatre](g17-12.jpg)](g17-12.jpg) | [![A lone pedestrian under an umbrella](g17-12-rain.jpg)](g17-12-rain.jpg) |

[Across the road in Old Dhaka](g17-10.jpg), pedestrians pass between the camera and the two cricket players. The Banasree close-up gives a better view of the bat. In rain, passing umbrellas partly obscure the Gulshan school group. The two profiles produced 48 views at 1440 × 900. Camera, weather, clock and traffic records matched between M4 and High.

The [street replay](../Unreal/capture-g17.py) visits two locations per activity. The [placement code](../Unreal/Source/DhakaLife/StreetLife.cpp) found 2,947 places where the groups can appear. Each group needs room on the pavement and yields to nearby players, travellers and shop customers. The schedules and density are fictional. The groups use the shared cast, crowd budget and weather effects. They add no new interaction targets.

| Activity | Places | When to look |
| --- | ---: | --- |
| School uniforms | 103 | On approaches to school route endpoints from 07:15 to 08:30 on school days and from five minutes before dismissal to 25 minutes after |
| Office commute | 183 | In Gulshan and office districts on workdays from 08:30 to 09:45 and 16:30 to 18:00 |
| Gatekeepers | 1,794 | Beside apartment entrances from 06:00 to 22:00 |
| Tea-stall adda | 79 | At busy, stocked tea counters before 10:00 and during the local afternoon tea period |
| Lane cricket | 428 | Along narrow streets without parking from 15:45 on workdays or 14:30 on days off until ten minutes before sunset, when dry |
| Evening walks | 360 | From 45 minutes before sunset until 105 minutes after, with more pairs around Hatirjheel |

The [native checks](../Unreal/Tests/StreetLife.cpp) cover schedules at all fitted locations. They sample 26 seconds of motion at five places per activity, checking feet on paving, spacing, props, guard greetings, tea glasses, ball flight and umbrellas. Selling out the tea counter clears the group. School and office trips stop on weekends and holidays.

The citywide suite passed all 201 spawns, 450 apartment entrances and 600 Local guide approaches. The four reference neighbourhoods passed dry and rainy walking and driving tests. Both full-day trips included tea, dinner, parking and groceries, and reloaded at home at 06:00 with Tk 862 in dry weather and Tk 957 in rain.

### G17 packaged performance

All eight Road 5 runs met the [timing and memory budgets](#provisional-budgets-for-the-next-graphics-pass) on a 16 GiB Apple M4. The Mac Development package ran at 1440 × 900 with isolated saves, audio, HUD and VSync off. These times cover the standard walk and drive in Banasree. The separate G17 views check the six groups at other locations.

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.54 | 9.95 | 9.48 | 1 | 4,035 | 7.91% |
| High | Daylight | 12.54 | 14.39 | 14.06 | 0 | 3,787 | 7.58% |
| M4 | Sunset | 10.11 | 11.83 | 12.15 | 0 | 3,740 | 7.84% |
| High | Sunset | 16.03 | 18.95 | 19.86 | 0 | 3,803 | 7.45% |
| M4 | Night | 10.36 | 12.47 | 12.20 | 0 | 3,749 | 6.51% |
| High | Night | 16.81 | 19.00 | 19.31 | 0 | 3,800 | 7.42% |
| M4 | Monsoon | 9.72 | 13.89 | 13.47 | 0 | 3,785 | 8.43% |
| High | Monsoon | 20.15 | 23.33 | 23.95 | 0 | 3,865 | 9.50% |

All 96 checkpoints and 13,046 frame records matched [G16](#g16-packaged-performance) outside timing and memory. The moving vehicle counts at four night checkpoints on each profile still differ from the original G1 recording, as they have since G14.

The only interval above 50 ms in 12,526 measurements was in the apartment on M4 daylight. It took 56.97 ms on frame 107. A second run paused for 58.84 ms on frame 105. The cause remains open. The repeat stayed within budget at 12.54 ms for the route 95th percentile, 12.27 ms for driving and 3,759 MiB peak memory.

Both High monsoon runs with three extra CPU workers met the budgets. At 42.45% estimated background CPU, 19 intervals exceeded 50 ms, including one while driving. The longest took 75.58 ms at the corner on frame 713. The route and driving 95th percentiles were 37.33 and 36.89 ms, with 3,847 MiB peak memory. On repeat at 34.35% background CPU, the longest interval was 28.21 ms. The two 95th percentiles fell to 19.84 and 20.48 ms, with 3,864 MiB peak memory.

All three repeats matched G16 outside timing and memory. A separate High check with the HUD on showed the apartment controls, school run notice and gate prompts clearly.

From the Unreal directory, compare with a local G16 capture using `python3 capture-g1.py --shoulders --before Saved/G16/citywide --output Saved/G17/citywide`. To repeat the stress test, run `python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --output Saved/G17/loaded`. Choose a fresh output directory each time.

## G18 atmosphere and sound

At 06:40 winter fog softens the far end of the avenue in Gulshan and the opposite bank of Hatirjheel. Look for the near lane markings and the faces by the rail. The [packaged gallery](../Unreal/README.md#g18-atmosphere-and-sound) revisits twelve views at the same local times in heavy monsoon rain. These stills come from High at 1440 × 900.

| Gulshan | Hatirjheel |
| --- | --- |
| ![Winter fog along the avenue, with a rickshaw on the near lane](g18-01.jpg) | ![Walkers beside the lake with buildings fading into fog across the water](g18-02.jpg) |
| ![Coral and saffron krishnachura clusters above the market sign](g18-05.jpg) | ![A myna perched on the right post of the lake railing](g18-04.jpg) |

### Birds, flowers and street animals

At 07:40 a myna stands between the pots in Banasree. In the monsoon the bird leaves and the cannas flower. By the lake, look on the caps of the masonry posts. Bird calls come from nearby perches or trees and get less frequent after the morning.

| Banasree in May | Banasree in the monsoon |
| --- | --- |
| ![A small bird on a brick wall between clay pots](g18-03.jpg) | ![Pink flowers above two of the pots in rain](g18-03-rain.jpg) |

The tabby turns its head while the dog sleeps. A passer-by crosses the right side of the Banasree view. Look on the left seat for the cat. The dog stays under cover in the rain. These animals use the existing benches, leaving the clear pavement and shop approaches unchanged.

| Banasree | Gulshan |
| --- | --- |
| ![Ginger cat sitting on the left of a bench](g18-07.jpg) | ![Sleeping dog beneath the wooden slats of a bench](g18-06.jpg) |

### Evening and rain

Visit Old Dhaka at 19:40 and 22:30. The signs dim and the light on the pavement recedes after closing. In the rain, watch the narrow currents move along the kerb toward the low spots. The water depth used for walking and driving is unchanged.

| During service | After closing |
| --- | --- |
| ![Bright shop signs and customers on an Old Dhaka street](g18-09.jpg) | ![The same street with dimmer signs and fewer walkers](g18-11.jpg) |
| **Old Dhaka in the rain** | **Banasree gutter** |
| ![Evening light reflecting from the wet road](g18-09-rain.jpg) | ![Runoff alongside drain covers and paving](g18-08-rain.jpg) |

### Listening route

Run `./test-native.sh --g18` from `Unreal` and play `Saved/DhakaAtmosphere.wav`. Each six-second sample starts with the same mixer state. The listener stays still to isolate location, time and weather.

| Start | Location | Listen for |
| --- | --- | --- |
| 0 and 6 s | Banasree garden | Morning broom strokes and a bird call, then intermittent crickets at night. |
| 12, 18 and 24 s | Old Dhaka market | Crates and a weighing pan during evening service. The scales fall silent after closing and during the Friday break. |
| 30 and 36 s | Hatirjheel | Water against the bank, then frogs after sunset. |
| 42 s | Banasree drain | Water bubbling through a grate under sustained rain. |

The native check found 419 occupied perches in dry daylight, 920 cats and 910 sleeping dogs. All 2,572 courtyard walls carried blooms in the monsoon. The check verifies the positions of the attachment points and the weather rules. The two packaged galleries have matching camera, clock, weather and traffic records for all 24 views. Separate HUD checks show the apartment controls and the gate and conversation prompts on the street.

### G18 packaged performance

The Mac Development package ran at 1440 × 900 on a 16 GiB Apple M4. The standard Road 5 shoulder replays use isolated saves with audio, HUD and VSync off. Compare the route and driving columns with the [budgets](#provisional-budgets-for-the-next-graphics-pass).

| Profile | Condition | Median ms | Route 95th ms | Drive 95th ms | Over 50 ms | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 | Daylight | 8.69 | 10.60 | 10.07 | 0 | 3,870 | 11.56% |
| High | Daylight | 13.12 | 14.97 | 15.12 | 0 | 3,785 | 7.67% |
| M4 | Sunset | 10.41 | 12.64 | 12.65 | 0 | 3,751 | 8.32% |
| High | Sunset | 16.66 | 19.17 | 20.41 | 0 | 3,803 | 5.51% |
| M4 | Night | 9.76 | 10.88 | 11.10 | 0 | 3,739 | 4.21% |
| High | Night | 15.61 | 17.65 | 17.74 | 0 | 3,788 | 16.32% |
| M4 | Monsoon | 8.71 | 10.53 | 10.58 | 0 | 3,733 | 6.95% |
| High | Monsoon | 18.90 | 23.64 | 24.14 | 1 | 3,866 | 7.03% |

All eight completed runs met the budgets. The 96 checkpoints and all 13,046 frame records matched [G17](#g17-packaged-performance) outside timing and memory. The moving vehicle count still differs from G1 at four night checkpoints on each profile. The first High night launch ended with SIGSEGV before writing a log. The table uses the relaunch. The cause of that startup failure remains open.

With audio and master recording enabled separately on M4, the 15.49 s daylight and 18.13 s monsoon recordings peaked at 0.137 and 0.123 of full scale. Both met the budgets. The daylight recording reached 4,076 MiB and paused for 53.92 ms in the apartment on frame 110. Rain reached 3,770 MiB and stayed under 50 ms throughout.

The native checks passed all 201 spawns, 450 apartment entrances and 600 Local guide approaches. Walking and driving passed in the four reference areas in dry weather and rain. Both full-day trips reloaded at home at 06:00 with the parked sedan, groceries, contact and funds intact. The wallet held Tk 862 after the dry trip and Tk 957 after the rainy trip.

#### High monsoon repeats

With three additional CPU workers, the first run missed the 50 ms driving limit. The second passed. Both runs matched G17 outside timing and memory.

| Background CPU | Route 95th ms | Drive 95th ms | Over 50 ms | Driving over 50 ms | Longest ms | Peak MiB |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 41.92% | 48.94 | 53.76 | 70 | 46 | 143.18 | 3,852 |
| 39.80% | 38.99 | 40.37 | 10 | 2 | 65.34 | 3,823 |

The first run paused for 143.18 ms while boarding and 141.22 ms while driving. The second run's longest interval was on the walk back. These timings show that stalls under load remain intermittent.

Without extra workers, one of the 12,526 measured intervals across the eight standard runs exceeded 50 ms. High monsoon took 70.17 ms on drive frame 1281. On the final repeat that frame took 28.41 ms, with two other intervals above 50 ms and a maximum of 58.85 ms. The repeat matched G17 outside timing and memory. Its route and driving 95th percentiles were 27.12 and 29.10 ms, with 3,870 MiB peak memory.

From `Unreal`, use `python3 capture-g1.py --shoulders --before Saved/G17/citywide --output Saved/G18/citywide` for the comparison if the G17 capture is available. For the loaded repeat use `python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --output Saved/G18/loaded`. Use a new output directory for each run.

## Street loading and simulation performance

On an Apple M4 with 16 GiB of memory, the largest CPU savings came from reusing pavement clipping buffers, indexing streets inside dense blocks and counting groups of residents whose activity stays the same across neighbouring timetable offsets. Drivers now share a list of pedestrian positions within each traffic step.

### Native tick time

The figures below are medians of three runs per build, alternating the original build (`fac8331`) and the changes on the same city archive. Run `./test-native.sh --benchmark` from `Unreal` to repeat the six scenarios. A tick includes the simulation and draw list. Unreal rendering and GPU time are measured separately.

| Scenario | Mean before (ms) | Mean after (ms) | 95th before (ms) | 95th after (ms) |
| --- | ---: | ---: | ---: | ---: |
| Street | 0.473 | 0.456 | 0.634 | 0.612 |
| Map | 0.231 | 0.235 | 0.323 | 0.296 |
| Apartment | 0.475 | 0.376 | 2.686 | 1.304 |
| All 201 spawns | 9.584 | 6.451 | 19.232 | 12.398 |
| Dense traffic | 0.551 | 0.529 | 0.724 | 0.722 |
| Fast forward | 1.764 | 1.658 | 4.717 | 3.450 |

All six benchmark checksums matched. Separate comparisons matched the generated geometry for all 140,255 road links and the activity totals at every minute of days 0, 5 and 116. The native tests also compare street height and the chosen road against a full block scan. The systems test compares shifted activity counts with individual schedules through a full day.

### Road 5 frame times

These Mac Development captures used `capture-g1.py --shoulders --gpu-stats` at 1440 × 900. The builds used identical graphics settings, city data and replay inputs. The 3,363 replay records matched outside timing and memory. Shared food meshes now build during initial loading, which the route timer excludes. Trees and awnings retain wind animation while rigid facades skip vertex displacement.

| Profile | Build | Route median (ms) | Route 95th (ms) | Drive 95th (ms) | Peak MiB | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 day | Before | 8.48 | 9.52 | 9.17 | 3,815 | 10.29% |
| M4 day | After | 8.56 | 10.37 | 9.97 | 3,830 | 9.11% |
| High rain | Before | 19.11 | 20.99 | 21.28 | 3,950 | 8.33% |
| High rain | After | 20.43 | 23.22 | 24.13 | 3,961 | 11.68% |

Peak game-thread mesh creation across the counter and dining sections fell from 10.29 to 0.41 ms in daylight and from 10.11 to 0.32 ms in rain. The slowest daylight dining frame fell from 14.80 to 9.02 ms. The rain dining frame rose from 19.49 to 20.39 ms. GPU time dominated the outdoor route. Both profiled runs met the budgets, but neither demonstrated a whole-route speedup. Two intervals exceeded 50 ms across the four captures, both at the end of the route, before in daylight (53.33 ms) and after in rain (57.28 ms).

Three High rain runs with three compression workers also overlapped other work on the Mac. All three missed the 50 ms route and driving limits. The first overlapped compilation, the second overlapped packaging and the third overlapped a separate night replay that launched midway through the route. These measurements include contention from those jobs.

| Other work | Background CPU | Route 95th (ms) | Drive 95th (ms) | Longest (ms) | Frames over 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Compilation | 81.11% | 264.45 | 456.21 | 4,309.42 | 193 |
| Packaging | 56.48% | 51.32 | 57.03 | 107.70 | 94 |
| Night replay | 52.69% | 111.42 | 210.21 | 1,899.88 | 416 |

## Outdoor frame times under load

The Mac renderer now batches visibility work in larger groups and limits directional shadow maps to 1,024 pixels per side. High still uses three cascades, with a range of 52 world units to cover the 42-unit perspective street and the camera offset. M4 keeps its two cascades and 35-unit range.

While the mirrored wet street is active, screen-space reflections use fewer rays. Small camera movements can reuse one frame of the blurred road reflection. Ripples, highlights and the main view still update every frame. The reuse allowance ends at 3.5 Unreal units of camera travel or 0.2 degrees of rotation per axis. It never applies to a moving river view, a field-of-view change or a lightning change.

Background walkers under 72 pixels tall can reuse one pose on alternating frames. Movement continues every frame and the next bone update includes the elapsed time. A new outfit, action or carried prop triggers an immediate update. The crowd limit, traffic simulation, rain and scene resolution stay the same.

From `Unreal`, run `python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3` in separate launches without other builds or games running. The `outdoor` entry in `summary.json` pools the measured gate, walk, handoff, corner, board, drive and return intervals. Its p99 measures the slow tail of those frames. The route still includes the indoor sections and shutdown. Use a separate launch with `--gpu-stats` for pass timings.

On the 16 GiB Apple M4 at 1440 × 900, the profiled High monsoon drive without added workers went from 20.52 to 16.37 ms median GPU time. Median shadow depth fell from 4.85 to 3.22 ms and screen-space reflections from 0.75 to 0.34 ms. Outdoor p95 fell from 22.96 to 19.36 ms. The revised run peaked at 4,094 MiB and had one 68.95 ms interval at profiler shutdown on frame 1774. The two builds matched on all 1,786 camera and simulation records, excluding time spent rendering and peak memory.

Each row below covers 1,334 measured outdoor frames with three compression workers and profiling off. Times are milliseconds. The baseline includes the earlier simulation, mesh and instance optimizations.

| Run | Background CPU | Outdoor median | Outdoor p95 | Outdoor p99 | Worst outdoor | Outdoor >50 ms | Drive >50 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Before 1 | 41.15% | 20.77 | 23.80 | 25.87 | 54.20 | 1 | 0 |
| Before 2 | 39.80% | 30.57 | 44.49 | 57.42 | 183.27 | 31 | 19 |
| After 1 | 40.49% | 20.84 | 32.04 | 37.38 | 43.82 | 0 | 0 |
| After 2 | 40.99% | 25.59 | 45.94 | 54.62 | 86.75 | 40 | 9 |
| After 3 | 37.43% | 24.67 | 37.20 | 41.93 | 51.65 | 1 | 1 |
| After 4 | 37.95% | 24.47 | 35.61 | 43.75 | 60.86 | 6 | 1 |

The first two runs per build had similar background load. Pooled driving p95 improved from 40.35 to 36.92 ms. The worst outdoor pause more than halved, but outdoor stalls increased from 32 to 40, mostly outside the drive. All four revised runs met the route, driving and memory limits. A separate loaded trace still showed render-thread waits for visibility work and 31 outdoor stalls. The two later controls had lighter background load. Disabling the separate RHI thread in two comparable trials raised the outdoor median from 24.52 to 26.38 ms and p99 from 42.16 to 43.29 ms, so the launcher keeps the standard thread configuration.

The final M4 daylight and night runs without added workers had no stalls over 50 ms. Outdoor p95 was 14.38 and 15.90 ms respectively, up from 13.39 and 12.67 ms in the earlier captures. Both matched the earlier replay data outside timing and memory. The High monsoon gains do not establish a speedup on every profile.

## Outdoor stalls on foot

The walking replay advances the simulation by 100 ms per step. The previous 50–51 ms simulation limits caused a full crowd pose update and a new wet-road view on every walking step, even when the game displayed frames 20 ms apart. The renderer now checks the displayed frame interval separately. It can reuse a single frame through a 100 ms simulation step if the frame interval stays at or below 1/15 second. Walkers with more than an eighth of a stride of movement get an immediate pose update. The existing proximity, prop and camera checks still apply.

The first street view can introduce more than 100 people. While the player is inside the apartment the game now prepares up to two hidden, unticked character components per frame using time left in the 1.5 ms street preparation budget. They share the regular spare pool. An early exit can still create missing characters immediately.

On the 16 GiB M4, the three-worker High monsoon trace recorded 7.81 ms changing outfits on the first street frame before the change and 1.49 ms after. At four workers the same measurement fell from 9.97 to 1.27 ms. The revised renderer submitted 441 mirror captures across 784 timed outdoor frames on foot in the three-worker trace. Each of the four-worker and three-worker traces was a separate launch from the budget runs.

These Road 5 series each pool three consecutive unprofiled launches at 1440 × 900. Each includes 2,352 on-foot intervals and 1,650 driving intervals. The `outdoor_on_foot` report counts gate, walk, handoff, corner, board and return. Frame 267 introduces the crowd but still carries the apartment label, so it stays in the full-route figures. All 1,786 replay records per launch matched outside timing and memory.

| Build and series | Workers | On-foot median (ms) | On-foot p95 (ms) | On-foot p99 (ms) | On-foot >50 ms | Driving >50 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Before | 3 | 18.60 | 20.89 | 22.64 | 0 | 2 |
| Revised, initial | 3 | 17.56 | 21.53 | 25.06 | 0 | 0 |
| Before | 4 | 19.30 | 22.89 | 28.74 | 2 | 1 |
| Revised, initial | 4 | 21.08 | 41.50 | 52.12 | 37 | 29 |
| Revised, sustained load | 3 | 23.26 | 40.32 | 58.40 | 45 | 25 |

The original and revised series ran at different times. The reduction in first-frame outfit work did not translate into a consistent reduction in stalls. On the first revised four-worker series 30 of the 37 on-foot stalls were on the return leg. In two later four-worker repeats, 12 and 51 on-foot frames exceeded 50 ms. The second repeat reached 273.25 ms and missed the driving budget. A further run overlapped compilation of a system diagnostic and had 83 on-foot stalls, so it is excluded from the comparison. No changes to worker priority, worker count, Metal submission or occlusion buffering from the trials were retained.

## Sustained load on the return walk

The 240 timed steps home follow 550 driving intervals. After the car stops the street still has moving traffic and a full crowd. The earlier three-worker series recorded 26 of its 45 outdoor walking stalls on those last 240 steps per run. The hot four-worker trace showed the render thread waiting for other tasks during long frames. Staggering more poses and reusing the road mirror for a second frame had little effect on its own. Three paired launches recorded 51 return stalls before that experiment and 48 after it, with more stalls elsewhere on foot.

The renderer now carries its recent frame history across leaving a vehicle. A frame over 25 ms adds four points and a quicker frame takes one away. At 16 points, High uses two shorter shadow cascades, fewer local lights, and the sky and ripple shading for wet roads. It skips the extra road view, screen-space reflections, ambient occlusion and bloom. The river keeps its own reflected view. The display setting, scene resolution, simulated rain, traffic and crowd are unchanged. Recovery takes 120 frames at or below 20 ms, with a 16-frame penalty for each new miss up to the original 120. Going indoors or opening a menu resets the history.

During pressure, ordinary background walkers below 144 pixels can reuse one pose while their transform still updates. Below 112 pixels, the renderer uses the analytical street surface for both feet and allows up to a quarter stride between evaluations on frames up to 40 ms. A new action, prop change or nearby walker still gets the full update.

For a sustained run, use `python3 capture-g1.py --shoulders --condition rain --profile High --cpu-workers 4 --repeat 5` from `Unreal`. Each launch uses fresh temporary saves and the same compression workers keep running between launches. Inspect `legs.return`, `outdoor_on_foot`, `drive` and `reduced_effects_intervals` in each run's `summary.json`. The last field counts how many times High switched to lighter passes.

The packaged M4 measurements below use High monsoon at 1440 × 900 and 100% scene scale. The earlier four-worker control consisted of three launches interleaved with the pose and mirror experiment. Each revised series ran consecutively. Values pool measured intervals across launches. Each launch includes 240 return intervals, 784 on foot including the return, and 550 driving.

| Series | Workers | Return p95 (ms) | Return p99 (ms) | Return max (ms) | Return >50 ms | On foot >50 ms | Driving >50 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Earlier, three sustained runs | 3 | 46.16 | 68.83 | 100.36 | 26 | 45 | 25 |
| Earlier, three controls | 4 | 51.64 | 78.24 | 100.00 | 51 | 115 | 137 |
| Adaptive, five runs | 4 | 24.56 | 29.49 | 34.06 | 0 | 0 | 0 |
| Adaptive, last three of those five | 4 | 24.62 | 31.53 | 34.06 | 0 | 0 | 0 |
| Adaptive, following three runs | 3 | 25.26 | 31.53 | 37.74 | 0 | 0 | 0 |

All eight adaptive launches met the route, driving and memory budgets. Each matched all 1,786 records of the earlier sustained replay outside frame time and memory, including the camera, traffic and crowd. The existing driver checkpoint differences against the original G1 reference remain. Peak memory was 3,961 MiB. The four-worker series switched to reduced effects 3, 0, 1, 4 and 6 times respectively. The following three-worker series switched 6, 8 and 7 times. Changes to shadows and wet-road reflections may be visible at those transitions.

The same number of compression workers does not ensure identical contention. Estimated background CPU in the final three four-worker launches was 43–44% compared with 51–57% in the earlier controls. The three-worker series saw 34–35% compared with 42–44% earlier. These are measured outcomes on one Mac. The differences cannot be attributed entirely to the renderer.

In a separate four-worker profile, the lighter passes stayed active for all 240 return frames. Character drawing averaged 3.40 ms and the renderer submitted no extra road views on that leg. Its 120.67 ms profiler shutdown frame was recorded under `done`. The next two launches overlapped clamshell sleep, dark wake and maintenance sleep in the Mac power log. They recorded 59 and 2 return stalls, peaking at 363.99 and 174.79 ms respectively. They are excluded from the uninterrupted series above. The following awake run at 51.76% estimated background CPU recorded one 58.63 ms outbound walk frame and no return or driving stalls.

One earlier attempt at the five-run series stopped on its second launch before gameplay. The Mac crash report recorded an access violation on a background worker creating a Metal render pipeline. The cause is unresolved. The table uses the complete restarted series.

## Distant pedestrian poses

The generated cast shares 384 poses sampled from the existing animation graph during startup. Each walk and idle cycle has 48 samples for each combination of bag and umbrella. A pavement walker enters the cache below 96 projected pixels and leaves at 112 pixels. Each keeps their own position, heading, clothing and phase. The renderer uses the lower-detail mesh, level pavement and simplified facial and cloth motion while sharing. Hand sockets still drive props. A changed prop, new action, close view or interaction restores individual evaluation. Players, named residents, vendors and riders keep the regular path.

On the 16 GiB M4 at 1440 × 900, each profiled High pair used the same Mac Development package with and without `--full-poses`. The figures pool the measured outdoor frames within one launch per row. Character CPU is the game-thread time in `DhakaDrawPerson` across **all** characters. Shared counts are median walkers per frame. GPU time overlaps the game thread.

| Route | Sharing | Shared | Character CPU median / p95 (ms) | GPU median (ms) | Frame median / p95 (ms) | Background CPU |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Day | Off | 0 | 2.36 / 2.81 | 13.41 | 13.54 / 15.00 | 20.76% |
| Day | On | 36 | 1.86 / 2.67 | 13.54 | 13.70 / 15.30 | 17.34% |
| Rain | Off | 0 | 1.81 / 2.44 | 17.67 | 17.45 / 20.56 | 9.11% |
| Rain | On | 51 | 1.10 / 1.65 | 17.43 | 17.40 / 20.47 | 13.70% |

All 1,577 daylight and 1,786 rain replay records matched within each pair except timing and peak memory. The median outdoor count was 113 characters. No profiled run used reduced effects or exceeded 50 ms outdoors. Both rain runs paused at profiler shutdown on frame 1774 (143 ms off, 181 ms on). The earlier package measured 1.76 ms character CPU in daylight and 1.54 ms in rain, with different background load. These comparisons show savings in the paired character timings with substantial variation between launches. They do not establish a general FPS increase.

Without profiling, M4 daylight recorded 13.37 ms outdoor p95 and no pauses over 50 ms. Three High rain runs with three compression workers met the route, driving and memory budgets and matched all replay records outside timing and memory. The first run with sharing recorded 25.73 ms outdoor p95 with pauses of 141 and 66 ms on frames 354 and 642. The control recorded 25.47 ms with no pauses over 50 ms. The repeat with sharing recorded 24.81 ms with pauses of 53 and 179 ms on frames 548 and 904. Frames 354 and 642 took 14.90 and 20.74 ms on the repeat. The pauses on foot remain unresolved.

A separate profiled pair with three workers measured 38.99% background CPU with sharing off and 38.88% with it on. Median outdoor character CPU fell from 2.60 to 1.93 ms and p95 fell from 5.00 to 3.77 ms. Outdoor frame p95 went from 25.54 to 26.77 ms. Each launch had one outdoor interval above 50 ms. The control took 54.03 ms at the corner. The shared run took 139.92 ms on drive frame 1106, with 3.93 ms in character drawing and zero shared walkers on the aligned sample. The profile does not identify the cause of the earlier walking pauses.

## Mac shadow culling

Mac now sets `r.Shadow.RadiusThreshold=0.065`. Unreal skips drawing objects with small projected bounds into dynamic shadow maps earlier as the camera moves away. Their visible meshes remain. The shadow map resolution, cascade ranges, light counts and contact shadows are unchanged. A small object’s shadow can disappear sooner, especially in motion.

The following Road 5 shoulder replays used the High profile at 1440 × 900 on a 16 GiB M4. Each row compares one packaged Development run before and one after with `--gpu-stats`. Times are outdoor median / p95 in milliseconds. Shadow depth is the GPU cost of drawing shadow maps, one part of each frame.

| Condition | Shadow depth before | Shadow depth after | Frame before | Frame after | Background CPU before → after |
| --- | ---: | ---: | ---: | ---: | ---: |
| Day | 2.08 / 3.26 | 1.67 / 2.83 | 13.08 / 14.32 | 12.72 / 14.32 | 17.02% → 19.01% |
| Rain | 3.01 / 4.77 | 2.39 / 3.77 | 17.62 / 21.05 | 16.37 / 19.66 | 16.93% → 11.88% |
| Night | 3.44 / 5.00 | 3.18 / 4.37 | 16.18 / 18.75 | 16.34 / 18.19 | 10.48% → 11.68% |

All 4,945 replay records matched within pairs outside timing and peak memory. No run switched to reduced effects. Shadow depth improved in all three conditions. Overall median frame time improved in daylight and rain and rose slightly at night. Background load varied between launches, so the frame time changes cannot be attributed entirely to shadow culling.

Across nine matched gate, pavement and driving screenshots, the largest mean absolute pixel difference was 0.017% of full scale at the rainy gate. Still images cannot rule out shadow popping. The only outdoor pause over 50 ms in the table was 69.87 ms at that gate on frame 270. A repeat took 27.78 ms there and 51.71 ms on drive frame 1305. It switched to reduced effects twice, so its 2.03 ms median shadow depth is excluded from the comparison.

Unprofiled M4 sunset had one 74.24 ms driving frame and no pauses over 50 ms on repeat. With three compression workers, two unprofiled High rain runs met the route, driving and memory budgets at 46.93% and 41.11% estimated background CPU. Both switched to reduced effects four times. Outdoor p95 was 36.69 and 27.13 ms, with 13 and 2 frames over 50 ms respectively. The longest pause was 160.03 ms on the return walk. The cause of these intermittent stalls remains unresolved.

## G19 Banasree showcase

Watch the same 200 metres of Road 5 in the Mac Development build. Each film plays the starting street on the **left** and the revised street on the **right**. Both sides start in the apartment, cross to Shital Tea House, stop for tea, walk to Avenue 03, visit the restaurant, drive east and return home on foot.

| High at 1440 × 900 | Recorded steps per build | Film length | What to watch |
| --- | ---: | ---: | --- |
| [Daylight](g19/day.mp4) | 1,577 | 1:54 | Look for the canopy at 0:15, the cup at 0:24 and the painted rickshaw at 0:47. |
| [Sunset](g19/sunset.mp4) | 1,576 | 1:54 | Follow the west wall from 0:34 until the crossing opens up. |
| [Night](g19/night.mp4) | 1,582 | 1:55 | Compare the fascia with the pavement. The outdoor exchange pauses for supper. The player still buys tea indoors. |
| [Monsoon](g19/rain.mp4) | 1,786 | 2:05 | Check umbrella clearance at the gate, then follow the kerb through the windshield. |

The films show every scripted step without cuts. The walk uses 100 ms steps and most other actions use 50 ms steps. Playback holds each for two or one frames respectively at 20 fps. Each side of the paired copy is 640 × 400. The [recorder and review instructions](../Unreal/README.md#g19-banasree-showcase) cover the full-resolution movies, 13 stills per route, per-frame logs and synchronized viewer. The recordings are silent and use a fixed effects profile. Measure frame times separately.

The starting build adds the recorder to revision `651ea04` before the scenery edits. See the [package and city hashes](g19/builds.json) and [checkpoint records](g19/checkpoints.csv). Across all 6,521 paired steps the clock, weather, route legs, camera directions, visible character counts and moving and total traffic counts matched. The counts do not establish identical pedestrian positions.

The following camera moved differently on 782 steps, mostly along the pavement and on the return walk. Position changed on 202 daylight, 191 sunset, 143 night and 246 monsoon steps. Among the named checkpoints, only the pavement view in each condition and the rainy junction view changed position. The gate, tea exchange and driver views line up across builds.

### What changed on the walk

| Starting build | G19 |
| --- | --- |
| [![Original canopy from the gate](g19/before-gate.jpg)](g19/before-gate.jpg) | [![Wider canopy and higher sign](g19/day-gate.jpg)](g19/day-gate.jpg) |
| [![The original sign above the handoff](g19/before-handoff.jpg)](g19/before-handoff.jpg) | [![Cup against the new tea screen](g19/day-handoff.jpg)](g19/day-handoff.jpg) |
| [![Avenue 03 before the changes](g19/before-junction.jpg)](g19/before-junction.jpg) | [![Avenue 03 with the painted rickshaw behind pedestrians](g19/day-junction.jpg)](g19/day-junction.jpg) |

At the gate, the nine green and butter stripes span 94% of the shop width, up from 75%. [Two Banasree lot overrides](../Unreal/Data/City/world.json) raise the shop lintel and narrow the building beside the walk west. The designer’s height multiplier is 1.20. The shop still has one upper floor. Its address, doorway, serving positions and stock are unchanged. On the [opposite shoulder](g19/day-left.jpg), check that the screen’s painted flowers sit beside the faces and leave the centre clear.

The three replanted trees keep their original bases. Look for the mast tree behind the wall and the flatter krishnachura crowns beside the shop and the junction. Watch the painted rickshaw through the moving crowd. It belongs to the normal traffic simulation. Its position changes with the hour. A bus can temporarily cover the crossing.

### Playtest and clearance

- **Footage review.** In daylight the large lettering clears the faces and both camera sides show the cup. The west wall finishes earlier, though it still occupies much of the left edge during part of the walk. In the [driver’s-eye view](g19/day-driver.jpg) the kerbs lead into the shallow bend across Avenue 03. The existing replay uses an inspection camera behind the windshield on approach and returns to the ordinary driving view at the junction.
- **Human playtest pending.** Start without the HUD or a pin. Ask a player to find the tea stall, swap shoulders while watching the cup and describe where Road 5 continues at the junction. Record where they hesitate and whether they rely on the shop name, stripes or lanterns. The scripted route already knows the destination.
- **Automated checks.** The native route tests cover the gate framing, both faces and shared grip, tree locations, pavement access, live traffic, tea purchase and parked sedan after reload. The citywide checks passed at 201 spawns, 450 apartment entrances and 600 shop approaches. Both dry and rainy full-day trips passed the overnight reload.

### Next visual checks

Compare the [two lighting studies](art-direction.md#g19-road-5-studies). In G20, separate matte cotton, smooth painted wood and glazed china in the shade. In G21, give the lanterns and reflected wall light more influence over faces and hands. In G22, soften background signs and upper floors with distance while preserving the far kerb. In G23, break up the solid crown edges and their shadows without covering the nine stripes.

### G19 packaged performance

All eight standard shoulder replays met the [existing profile budgets](#provisional-budgets-for-the-next-graphics-pass) on a 16 GiB Apple M4 at 1440 × 900. The table gives whole-route median and 95th percentile, outdoor walking and driving 95th percentiles, and the number of measured intervals longer than 50 ms. Times are milliseconds. These are unprofiled runs with adaptive effects enabled.

| Profile and condition | Median | Route p95 | Foot p95 | Drive p95 | Over 50 ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 daylight | 9.18 | 15.38 | 16.35 | 11.96 | 0 | 3,878 |
| High daylight | 14.53 | 17.37 | 18.23 | 15.47 | 0 | 3,857 |
| M4 sunset | 11.15 | 15.40 | 16.22 | 14.25 | 2 | 3,798 |
| High sunset | 18.33 | 22.82 | 23.12 | 22.65 | 3 | 3,851 |
| M4 night | 12.01 | 17.78 | 19.72 | 16.86 | 6 | 3,809 |
| High night | 16.50 | 23.56 | 24.38 | 23.82 | 11 | 3,847 |
| M4 monsoon | 10.37 | 14.93 | 15.03 | 15.74 | 0 | 3,817 |
| High monsoon | 14.66 | 24.87 | 28.46 | 22.69 | 9 | 3,920 |

The eight replays matched the corresponding G19 High recordings on all 13,042 steps for camera, simulation clock, weather, character count and traffic. The original G1 driver checkpoint differences remain. High switched to reduced effects zero times in daylight, twice at sunset and five times each at night and in rain. The [performance records](g19/performance.csv) include counts above 16.67 and 33.33 ms, the longest interval and estimated background CPU load.

Each profile had 6,261 measured intervals across the four standard runs. M4 exceeded 33.33 ms on 12 intervals and High on 47. Both profiles had stalls, so the percentile results alone do not establish uninterrupted 30 fps.

With three CPU workers, High monsoon met the budgets at 42.13% estimated background CPU. The route median was 15.78 ms, walking p95 was 31.02 ms and driving p95 was 26.79 ms. Peak memory reached 3,910 MiB. Seven intervals exceeded 50 ms, including 181.58 ms on drive frame 1072.

The first M4 sunset return walk paused for 179.29 and 135.63 ms on frames 1411 and 1412. On repeat the longest return interval was 24.93 ms, but four intervals at the corner exceeded 50 ms, reaching 182.34 ms on frame 731. The repeat still met the route, driving and memory limits. The cause of these intermittent pauses remains unresolved.

## G20 painterly shading

[Watch the same walk and drive](g20/day.mp4) with G19 on the left and G20 on the right. The daylight film runs for 114.05 seconds at 20 fps. Pause at the gate at 00:15, the handoff at 00:24 and the approach to Avenue 03 at 01:15. The [still comparisons](art-direction.md#g20-painterly-shading) include the opposite shoulder and a separate evening storm.

The three High captures matched the corresponding G19 recordings on all 4,940 steps. Camera position, orientation, field of view, clock, weather, traffic, moving vehicles, character counts, checkpoint names and step lengths agreed. The [package hashes and chapter times](g20/replays.json) identify the new build. The city archive matches the [G19 build](g19/builds.json) byte for byte.

On the daylight High handoff, the shadow under the customer's sleeve is deeper and the upper edge stays bright. In the rectangle from (842, 509) to (916, 550), the 5th–95th percentile range of the per-pixel RGB average expanded from 186–216 to 173–217. On the teal panel above the cup, from (594, 268) to (824, 380), the range stayed narrow at 72–75 in G19 and 76–80 in G20. These samples use the lossless 1440 × 900 captures, with top-left origin and exclusive right and bottom edges. They describe those two patches only. Finding the shop unaided with the HUD hidden still needs a player test.

The native suite checked street detail and traffic at 201 spawns, 300 Local guide storefronts and 600 approaches. The Road 5 checks verified the canopy, screen, lantern and cup finish codes, the saucer and wrist positions, the Tk 20 purchase, parking and reload. See the [material and replay instructions](../Unreal/README.md#g20-painterly-shading).

### G20 packaged performance

All eight standard runs met the [route, driving and memory budgets](#provisional-budgets-for-the-next-graphics-pass) on a 16 GiB Apple M4 at 1440 × 900. Timings in milliseconds come from separate runs with adaptive effects enabled. Each run matched its G19 profile and weather across every step, 13,042 in total, excluding only frame time and memory.

| Profile and condition | Median | Route p95 | Foot p95 | Drive p95 | Over 50 ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 daylight | 8.37 | 9.44 | 9.64 | 9.22 | 0 | 3,875 |
| High daylight | 12.42 | 13.94 | 14.25 | 13.55 | 0 | 3,852 |
| M4 sunset | 9.76 | 11.47 | 11.47 | 11.75 | 0 | 3,809 |
| High sunset | 17.05 | 19.57 | 19.17 | 20.83 | 0 | 3,866 |
| M4 night | 9.28 | 11.35 | 11.49 | 11.44 | 0 | 3,837 |
| High night | 16.45 | 18.75 | 18.90 | 19.07 | 0 | 3,863 |
| M4 monsoon | 9.15 | 13.84 | 14.24 | 14.28 | 1 | 3,846 |
| High monsoon | 16.24 | 23.47 | 23.62 | 23.89 | 0 | 3,919 |

High kept full effects throughout the standard runs. Route p95 was lower in all eight comparisons with [G19](#g19-packaged-performance). Background CPU was also lower in every pair, so the difference cannot be attributed to the shader changes alone. See the [performance records](g20/performance.csv) for background load, long frames and the stress test.

With three background workers, High monsoon met the budgets at 38.99% estimated background CPU. Route p95 was 26.99 ms, driving p95 was 27.01 ms and peak memory was 3,895 MiB. High switched to reduced effects three times. Gate frame 270 took 53.92 ms and driving frame 1246 took 199.15 ms. Intermittent stalls under load remain unresolved.

The first M4 monsoon run paused for 72.01 ms at frame 1776, after returning home. That pause did not recur on repeat, but driving frames 1236 and 1237 took 84.92 and 75.20 ms. The repeat still met the budgets with route p95 of 14.88 ms and driving p95 of 14.80 ms. Both extra runs matched all 1,786 steps of their corresponding G19 routes.

## G21 lighting and shadows

[Noon and sunset](g21/walk.mp4) show the first 28 seconds of the same walk from the flat. The camera reaches the gate at 00:14.55 and the shared grip at 00:24.05. The noon handoff takes place at 11:59:45 on the game clock and the sunset handoff at 18:19:45. The noon run uses a new showcase start time. The standard daylight benchmark still visits the shop in the morning.

The [G19 and G21 sunset comparison](g21/sunset.mp4) continues to the junction. Across the full recordings, the 1,576 sunset steps and 1,786 rainy evening steps matched G19 in all recorded camera, timing schedule, weather, traffic and character fields. The city archive is byte-identical to G19. The [recording details](g21/replays.json) separate those comparisons from the deliberate shoulder changes within G21. Switching shoulders also changed the number of people drawn on 48 noon frames. It did not change the clock or traffic.

At noon and sunset both faces, the two hands and the rim are visible from either shoulder in the [handoff views](art-direction.md#g21-lighting-and-shadows). A bus briefly obscures the sign at the noon gate. The [rainy evening](g21/evening-handoff.jpg) is still the hardest case for the customer's face. The outline of his glasses and his eye remain visible, but the cheek is much darker than at sunset. Finding the shop unaided with the HUD hidden still needs a player test.

The contact shadow is visible in the lossless High sunset captures. Directly under the saucer, the average RGB value fell from 113.5 in G20 to 95.0 in G21. Six pixels lower on the palm, it stayed close to 109. The two samples use x = 681–716, y = 464–467 and y = 470–473, inclusive, measured from the top left of the 1440 × 900 handoff. These readings describe only those two patches.

The packaged animation check measured 60 planted-foot samples and six shared grips. The largest wrist error was 0.006 cm in rig space. The native [Road 5 tests](../Unreal/Tests/Banasree.cpp) cover the contact falloff, wall orientation, cloud response, noon clock, sightlines and grip. Citywide checks passed at 201 spawns, 300 storefronts and 600 approaches. The packaged M4 preview found both participants at all 150 tea counters and all 150 kitchens with the HUD visible. The full-day trips passed in dry weather and monsoon rain through return, sleep and reload.

The High district preview recorded eight matched camera pairs in daylight and rain. In Old Dhaka the painted signs remain distinct from the walls. In Gulshan the wet road reflects the pale sky. At Hatirjheel the opposite bank is faint in the daylight haze, a useful view for G22. See the [build and replay commands](../Unreal/README.md#g21-lighting-and-shadows).

### G21 packaged performance

All eight standard Mac runs met the [route, driving and memory budgets](#provisional-budgets-for-the-next-graphics-pass). The 13,042 replay steps matched G19 and G20 on every recorded field except frame time and peak memory. The table uses milliseconds on a 16 GiB Apple M4 at 1440 × 900 with adaptive effects enabled. Foot p95 covers outdoor walking only.

| Profile and condition | Median | Route p95 | Foot p95 | Drive p95 | Over 50 ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 daylight | 11.05 | 19.84 | 23.33 | 18.17 | 5 | 3,835 |
| High daylight | 14.72 | 19.35 | 20.75 | 16.70 | 2 | 3,850 |
| M4 sunset | 10.73 | 18.50 | 20.24 | 20.55 | 3 | 3,843 |
| High sunset | 18.16 | 23.17 | 24.47 | 23.34 | 3 | 3,880 |
| M4 night | 10.33 | 16.13 | 17.81 | 13.60 | 0 | 3,820 |
| High night | 17.03 | 20.31 | 20.90 | 20.31 | 0 | 3,844 |
| M4 monsoon | 10.00 | 14.70 | 15.82 | 14.90 | 1 | 3,898 |
| High monsoon | 15.62 | 22.28 | 22.40 | 22.44 | 3 | 3,910 |

Each profile recorded 6,261 measured intervals. M4 exceeded 16.67 ms on 382 intervals and 33.33 ms on 19. High exceeded those thresholds on 2,748 and 24 intervals respectively. High switched to reduced effects once in daylight and once at sunset. Seven of the eight route p95 values rose from G20. Background CPU was higher in every pair, so these runs cannot isolate the cost of the lighting changes. The [performance records](g21/performance.csv) include background load and repeats. The [stall log](g21/stalls.csv) lists every interval over 50 ms.

With three CPU workers active, the first High monsoon launch ended in `SIGBUS` after 1.62 seconds, before recording any replay steps. The Mac crash report places the fault on `PSOPrecompilePool #7` in the Metal driver's compute pipeline creation call from `FMetalComputeShader::GetPipeline`. This stack differs from the earlier AppKit memory tracker failures. The cause remains open. The same package completed all 1,786 steps on relaunch at 52.68% estimated background CPU. Route p95 was 29.14 ms, walking p95 was 31.16 ms, driving p95 was 25.65 ms and peak memory was 3,831 MiB. High switched to reduced effects four times. Eight frames exceeded 50 ms, with a maximum of 81.85 ms at the corner.

On the first M4 return walks, sunset frame 1327 took 186.03 ms and monsoon frame 1620 took 186.33 ms. Neither pause recurred. Both daylight profiles, M4 sunset and M4 monsoon completed repeats with no intervals over 33.33 ms. Background CPU was lower on each repeat. The initial stalls remain unresolved.

## G22 sky and distance

[Compare 16 matched views](g22/index.html) from Mac High at 1440 × 900. The first build adds the two inspection cameras to G21. The second uses the finished G22 sky and haze. [Dry](g22/day.csv) and [rain](g22/rain.csv) camera records matched across both builds and the G22 M4 pass, including game minute, rain and local traffic count. Each weather pair shares a local hour and lens. Changing the date can change the crowd, sunrise and sunset.

The first sky pass put too much light on the distant façades, especially at sunset. Reducing the density and cooling the fog tint brought the roof trim back against the clouds. The table compares patches from the lossless noon frames. Each cell is the 90th percentile minus the 10th percentile of 8-bit greyscale brightness. A wider spread means more local contrast.

| Patch | G21 dry | First pass dry | G22 dry | G22 monsoon |
| --- | ---: | ---: | ---: | ---: |
| Road 5 bus | 121 | 103 | 113 | 97 |
| Hatirjheel shopfront | 78 | 57 | 72 | 59 |
| Yellow tower | 50 | 34 | 46 | 33 |
| Far pink tower | 41 | 25 | 35 | 19 |

The sample rectangles in pixels from the top left are (574, 522, 200, 53) in view 03, then (1220, 456, 202, 80), (883, 292, 103, 211) and (530, 401, 112, 125) in view 04, each given as x, y, width, height. These readings include reflections and changes in lighting. They measure individual patches and cannot establish how easily a person can navigate the street.

In the [district checks](../Unreal/README.md#g22-sky-and-distance), the Old Dhaka signs stay distinct under the trees. On the Gulshan avenue the gap between the two glass towers remains visible in rain. On M4 the same clouds and skyline appear above Hatirjheel with a simpler water reflection. The initial M4 pass with the HUD visible found both participants at 150 tea counters and 150 kitchens. Native tests passed all 201 spawns, 600 approaches and the full-day trips through reload in dry weather and rain. Unaided recognition with the HUD hidden still needs a player test.

[Watch G19 and G22 side by side](g22/sunset.mp4). The clip starts at 00:36 in the walk and cuts at 00:16 to the drive starting at 01:14 in the original recordings. Look through the windscreen at the peach strip between the roofs before the camera pulls back. Buildings and trees hide most of the sky here. The fixed lakeside views give a clearer comparison of the cloud shapes. All 1,576 steps in the full sunset recordings match in the [replay comparison](g22/replays.json). The city archive is byte-identical to G19.

### G22 packaged performance

All eight standard runs met the [existing budgets](#provisional-budgets-for-the-next-graphics-pass) on the 16 GiB Apple M4. The 13,042 steps matched G19 and G21 on every field except elapsed frame time and peak memory. The original G1 driving checkpoints still differ. The table gives milliseconds for the route, outdoor walking and driving at 1440 × 900.

| Profile and condition | Median | Route p95 | Foot p95 | Drive p95 | Over 50 ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 daylight | 10.98 | 19.52 | 22.51 | 19.50 | 5 | 3,827 |
| High daylight | 14.78 | 16.90 | 17.09 | 16.75 | 0 | 3,866 |
| M4 sunset | 10.49 | 15.75 | 16.69 | 14.64 | 0 | 3,849 |
| High sunset | 18.45 | 21.73 | 21.51 | 22.95 | 0 | 3,883 |
| M4 night | 9.80 | 14.39 | 16.14 | 11.84 | 0 | 3,823 |
| High night | 16.91 | 19.75 | 20.28 | 19.44 | 0 | 3,865 |
| M4 monsoon | 9.92 | 14.33 | 14.64 | 14.39 | 0 | 3,829 |
| High monsoon | 15.88 | 23.57 | 23.77 | 23.89 | 0 | 3,929 |

Of 6,261 measured intervals per profile, M4 exceeded 16.67 ms on 254 and 33.33 ms on 16. High exceeded those thresholds on 2,728 and two respectively. High switched to reduced effects once in monsoon rain. No launch failed during these checks. See the [performance records](g22/performance.csv) and [frames over 50 ms](g22/stalls.csv).

M4 daylight had two long frames on the corner and three in the drive. The longest took 138.32 ms. On repeat the route p95 fell to 13.69 ms and the longest frame took 28.95 ms. Estimated background CPU also fell from 30% to 11%.

With three background workers, High monsoon reached 29.47 ms route p95, 27.82 ms on foot and 33.04 ms driving, with four intervals of reduced effects. A 53.61 ms corner frame and three consecutive driving frames over 50 ms, peaking at 146.89 ms, show that intermittent stalls remain under load.

## G23 vegetation

[Compare the Gulshan krishnachura with G18](g23/index.html) and switch to Road 5 for the gate, junction and drive. The gate and junction compare against the G19 showcase. The driving still uses G22 to isolate the vegetation change from the earlier lighting and sky work.

### What grew where

The game keeps all 175,677 tree sites. The species mix draws on [Dhaka field surveys](../MODEL_CREDITS.md#g23-vegetation). The counts below come from the loaded game city. Trees are placed procedurally, so these counts describe the game only.

| Broadleaf | Sites | Broadleaf | Sites | Palm | Sites |
| --- | ---: | --- | ---: | --- | ---: |
| Rain tree | 35,270 | Mahogany | 14,626 | Coconut | 13,359 |
| Mango | 32,364 | Bakul | 9,508 | Deshi khejur | 10,407 |
| Debdaru | 30,395 | Banyan | 3,619 | Tal | 9,961 |
| Krishnachura | 16,168 | | | | |

[Check the gallery](g23/index.html) one second apart using **Switch frames**. The dry grass study holds the camera and clock still. In the [image measurements](g23/gust.csv), the grass region had 13,476 pixels change by at least four grey levels, the shadow edge had 1,026 and the sunlit ground had none. The rectangles are in pixels from the top left of the original 1440 × 900 PNGs. The gallery uses compressed copies. Two frames show movement but cannot rule out flicker throughout the drive.

The [export checks](../Unreal/Tests/test_canopy.py) compare the positions and texture coordinates of every far leaf vertex with both nearer levels. All ten species passed. The two trunk footprints matched the original bounds within 0.000001 in normalized coordinates. The largest distant mesh uses 496 triangles. Small twigs, folds, fruit and vines can still disappear at distance.

### Playable route

The native checks covered all 201 spawns, every planted lot at three levels of detail, both approaches to 300 guide doors, the shoulder swap and dry and rainy full-day trips through reload. The packaged M4 counter checks found both participants at every tea counter and kitchen. All 300 camera records matched G22, as did the 16 High district records from Banasree, Old Dhaka, Gulshan and Hatirjheel. A player still needs to try finding the tea house with the HUD hidden.

[Watch G19 and G23 side by side](g23/day.mp4). The daylight clip uses 00:13–00:27, 00:41–00:50 and 01:14–01:30 of the two recordings. At the gate the mango leaves frame the sign across the street. Both faces and the cup are visible from either shoulder at the handoff. At 00:14 the clip cuts to the junction, where the crowd and then a bus briefly hide the rickshaw. At 00:23 look through the windscreen, then watch the gaps between the branches as the camera pulls back. The driver's eye is a replay inspection view.

At 00:32 in the clip, watch the krishnachura above the striped awning. In G19 the whole tree disappears when its crown overlaps the car. In G23 it stays in view and casts a shadow as the nearest leaves fade. This also held up when stepping through the six frames around the old cut. The [native regression test](../Unreal/Tests/Banasree.cpp) checks that the tree stays in the scene as the car passes.

The [recording comparison](g23/replays.json) matched G19 step for step in daylight, sunset, night, monsoon and rainy evening. The opposite shoulder also matched in daylight. The left shoulder check saves the handoff still and trace only. The five full recordings use the right shoulder.

### G23 packaged performance

All eight standard runs met the [frame-time and memory budgets](#provisional-budgets-for-the-next-graphics-pass) at 1440 × 900 on a 16 GiB Apple M4. The 13,042 steps matched G19 and G22 on every field except frame time and peak memory. The original G1 driving checkpoints still differ. Times below are in milliseconds.

| Profile and condition | Median | Route p95 | Foot p95 | Drive p95 | Over 50 ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 daylight | 11.91 | 19.60 | 21.09 | 18.40 | 1 | 3,867 |
| High daylight | 15.68 | 17.86 | 18.35 | 17.82 | 2 | 3,876 |
| M4 sunset | 11.17 | 14.56 | 15.39 | 13.58 | 0 | 3,835 |
| High sunset | 19.49 | 22.83 | 22.98 | 23.45 | 0 | 3,884 |
| M4 night | 10.75 | 13.06 | 13.28 | 13.27 | 0 | 3,798 |
| High night | 17.80 | 21.00 | 21.69 | 20.74 | 0 | 3,842 |
| M4 monsoon | 10.15 | 14.81 | 15.62 | 14.46 | 0 | 3,903 |
| High monsoon | 16.23 | 23.28 | 23.19 | 23.76 | 0 | 3,938 |

Of 6,261 measured intervals per profile, M4 exceeded 16.67 ms on 234 and 33.33 ms on four. High exceeded these thresholds on 3,276 and five respectively and reduced effects once in daylight. See the [frame times](g23/performance.csv) and [intervals over 50 ms](g23/stalls.csv).

All three long frames in the standard runs occurred at the gate in daylight. M4 recorded 99.28 ms while the video encoder was running. High recorded 64.27 and 59.77 ms after it stopped. On isolated repeats, route p95 fell to 11.98 ms on M4 and 16.69 ms on High. Neither repeat had a frame over 50 ms. Estimated background CPU fell from 43% to 6% for M4 and from 14% to 7% for High.

With three background workers, High monsoon reached 25.11 ms route p95, 26.23 ms on foot and 25.44 ms driving. Effects were reduced five times. Two frames exceeded 50 ms, one at the gate (58.15 ms) and one on the walk home (106.20 ms). The earlier build before the chase camera change (`initial/load`) had four stalls under the same test, peaking at 127.19 ms in the apartment. Both builds show intermittent pauses under load.

One weather preview exited before logging with code −11 and passed on automatic retry. This was a startup failure, separate from frame timing.

## G24 architecture

[Compare ten views of G23 and G24](g24/index.html). The eight building and shop pairs use the same packaged High cameras from G11 and G13. The walking pair comes from the recording at 00:35.80. The [night drive](g24/night-G24.jpg) uses the High driving checkpoint. The full capture set also includes 16 dry and wet G15 views in Banasree, Old Dhaka, Gulshan and Hatirjheel. Their camera, time, rain and traffic records matched G23.

The first pass put a line of identical dark lamps across the glass towers in Gulshan. In the [revised view](g24/gulshan-G24.jpg), the lamp position and size vary and some windows show plants, shelves or just sky. The room silhouettes are painted onto opaque windows. They give a sense of occupancy without adding occupants or changing the interior behind a playable door. The planter shapes still repeat and the finest detail fades on distant towers.

[Watch G23 on the left and G24 on the right](g24/day.mp4). The daylight clip pairs 00:33–00:45 on foot with 01:16–01:28 in the car. Look for marks beside the pipe before the walker turns the corner, then check the windows above the sedan. The [full recording comparison](g24/replays.json) matched G19 and G23 for all 1,577 steps, excluding elapsed frame time and memory. The movie uses 20 frames per second and fixed effects. The timing runs below use adaptive effects without video capture.

The [native checks](../Unreal/README.md#g24-architecture) covered 201 spawns, 600 approaches to 300 guide entrances, both Road 5 cameras and the dry and rainy full-day trips through reload. The bake tests check both return pipes and the step on all 16 ground floors, stable room coordinates through all three levels of detail and shutter coordinates across 32 shops and seven paired counter inserts. A player still needs to try finding Shital Tea House with the HUD hidden.

### G24 packaged performance

All eight standard runs met the [profile budgets](#provisional-budgets-for-the-next-graphics-pass) at 1440 × 900 on the 16 GiB Apple M4. The 13,042 recorded steps matched G19 and G23 on every field except frame time and peak memory. The older G1 camera and traffic differences remain. Times below are in milliseconds.

| Profile and condition | Median | Route p95 | Foot p95 | Drive p95 | Over 50 ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 daylight | 8.47 | 9.18 | 9.20 | 9.09 | 0 | 3,910 |
| High daylight | 12.85 | 13.90 | 13.92 | 14.06 | 0 | 3,878 |
| M4 sunset | 9.64 | 10.70 | 10.57 | 10.93 | 0 | 3,834 |
| High sunset | 16.12 | 18.38 | 17.89 | 19.12 | 0 | 3,890 |
| M4 night | 9.09 | 10.10 | 10.14 | 10.66 | 0 | 3,856 |
| High night | 14.63 | 16.56 | 16.38 | 16.83 | 0 | 3,873 |
| M4 monsoon | 8.30 | 9.27 | 9.32 | 9.19 | 0 | 3,890 |
| High monsoon | 13.37 | 18.22 | 18.26 | 18.36 | 0 | 3,945 |

Each profile had 6,261 measured intervals. M4 exceeded 16.67 ms on 22 and never exceeded 33.33 ms. High exceeded those thresholds on 1,054 and three respectively. High kept full effects throughout the standard runs. Estimated background CPU was lower than in the original G23 runs, so the faster times cannot be attributed to the new material alone. See the [frame times and load estimates](g24/performance.csv).

With three background compression workers running continuously, High monsoon recorded 19.18 ms on foot and 22.31 ms driving at p95. The repeat reached 24.42 ms and 24.39 ms respectively. Peak memory rose from 3,930 to 4,020 MiB. The runs had one and three intervals over 33.33 ms respectively, with none over 50 ms and no reductions in effects. Neither run reproduced G23’s intermittent stalls. No packaged game launch failed during the final checks.

## G25 street surfaces

[Compare 15 packaged views](g25/index.html) at the same G12, G13 and G14 cameras. At the [flower shop in rain](g25/gateRain-G25.jpg), the ramp still points to the blue doors. A walker hides the near end of the [drain](g25/drainRain-G25.jpg), leaving the iron grille visible. In [Gulshan](g25/gulshan-G25.jpg), the new patch stops short of the ramp. The separate G15 check matched G24 on camera, clock, rain and traffic in all 16 views of Banasree, Old Dhaka, Gulshan and Hatirjheel.

The [zebra stripes](g25/crossing-G25.jpg) remain visible in the [monsoon](g25/crossingRain-G25.jpg), though the brightest reflection washes out part of the stripe nearest the kerb. Across three stripes the paint averaged 103–110 levels brighter than the next gap in dry weather and 21–69 in rain. G24 gave 105–109 and 22–69 respectively. Recognizing the crossing while playing still needs a human test.

To repeat that comparison, use the 1440 × 900 High PNGs from [capture-g25.py](../Unreal/capture-g25.py). In each G14-Filter image take the mean of the 8-bit RGB channels over 10 × 10 squares starting at (225, 262), (153, 291) and (90, 320) from the top left. Subtract the mean of the same square 22 pixels lower.

### Contact and clearance

The [native Road 5 test](../Unreal/Tests/Banasree.cpp) reconstructed the four tyre centres from the submitted wheel transforms during the drive. All four stayed over asphalt. Each hub height matched the road height plus the rolling radius within 0.001 street units in both camera runs for daylight, sunset, night and rain. The paving relief is visual. The ramps and the floor under the tyres keep their original heights.

Two opposing paths 0.17 units apart cleared the gate, both drains, fruit cart and building supplies. Each path allows for a walker of radius 0.071. The test measures available space. Live crowd behaviour can still affect the gap. [Citywide checks](../Unreal/Tests/Native.cpp) passed at all 201 spawns and on both approaches to all 300 Local guide entrances. The dry and rainy [day trips](../Unreal/Tests/Day.cpp) both passed through the overnight reload.

[Watch the walk and drive](g25/day.mp4) with G24 on the left and G25 on the right. The first 12 seconds follow the paving between the wall and the crowd from 00:33 in the full recordings. The second half starts at 01:13, looking through the windscreen before the camera pulls back over the crossing. The [recording comparison](g25/replays.json) matched G19 and G24 for all 1,577 daylight steps outside timing and memory. The film uses fixed effects at 20 fps. The timing runs below use adaptive effects without recording video.

### G25 packaged performance

All eight standard runs met the [profile budgets](#provisional-budgets-for-the-next-graphics-pass) on the 16 GiB Apple M4 at 1440 × 900. The 13,042 recorded steps matched G19 and G24 across all fields except frame time and peak memory. The earlier differences against G1 remain in the driving checkpoints and moving traffic. Times below are in milliseconds. Foot p95 covers outdoor walking.

| Profile and weather | Median | Route p95 | Foot p95 | Drive p95 | Longest | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 8.46 | 9.22 | 9.14 | 9.08 | 22.96 | 3,833 |
| High day | 12.88 | 13.98 | 14.03 | 14.10 | 30.39 | 3,885 |
| M4 sunset | 9.66 | 10.63 | 10.60 | 10.95 | 28.71 | 3,838 |
| High sunset | 16.02 | 18.19 | 17.61 | 19.23 | 37.93 | 3,896 |
| M4 night | 9.10 | 10.06 | 10.09 | 10.35 | 28.54 | 3,857 |
| High night | 14.68 | 16.57 | 16.43 | 16.90 | 38.63 | 3,882 |
| M4 monsoon | 8.34 | 9.20 | 9.20 | 8.94 | 21.74 | 3,908 |
| High monsoon | 13.46 | 18.29 | 18.31 | 18.37 | 26.73 | 3,946 |

Of 12,522 measured intervals, 1,023 exceeded 16.67 ms. Four exceeded 33.33 ms, one on foot and three driving. None exceeded 50 ms. High retained full effects throughout. Each route p95 was within 0.2 ms of [G24](#g24-packaged-performance). See the [performance records](g25/performance.csv) for separate walking and driving counts and estimated background CPU load.

With three CPU workers running continuously, both High monsoon runs passed. Walking and driving p95 were 18.37 and 18.79 ms on the first run, then 19.53 and 22.11 ms on the second. Peak memory was 3,924 and 3,929 MiB. The second run switched to reduced effects once and recorded a 39.27 ms driving frame. Neither run exceeded 50 ms. All G25 packaged launches completed on the first attempt.

## G26 characters and rig

[Compare G25 with G26](g26/index.html) on the same High cameras. The last comparison shows the two G26 meshes at the same magnification. The [resident approach](../Unreal/capture-g26.py) uses the wardrobe backdrop and resident 0 from the population. Design 8 stayed in the same turquoise outfit at all six stops. The additional expression and finger controls rose from zero at 95 pixels of projected height to 41% at 162 pixels and full weight at 288 pixels. In the enlarged distant mesh, the parting is wider and the bob has sharper corners. Checking whether a player recognizes this resident on the street still needs a human playtest.

Across the 58 designs, the generator produced 26,176–34,676 triangles per detailed mesh and 2,680–4,160 per distant mesh. The native check matched 88 points on each face across the two meshes, including their feature tags and bone weights. It saved a Jade outfit with Copper hair, cleared the look and restored all three appearance indices. The wardrobe replay captured the same 103 views as G25, including walking, sitting and reaching in every design. The packaged animation check switched outfits on one component, released a phone and bag, then brought a distant walker with a bag and umbrella back to individual animation.

[Watch the landing, stairs, counter, ride and dinner](g26/motion.mp4). The clip uses 220 frames at 20 fps. The High replay matched G25 on all 15 shot records and 128 movement measurements. All 60 planted-foot samples were within 0.5 cm of the tread targets. At the [shared grip](g26/saucer-G26.jpg), the larger of the two wrist-offset errors was 0.006 cm for six samples. The [passenger](g26/ride-G26.jpg) stayed at 58.8 cm pelvis height for 40 frames. These checks measure socket and joint positions. The [phone close-up](g26/phone-G26.jpg) shows the fingers wrapping around the case. A separate native test checks the thumb against the glass in the full phone pose.

The G15 cameras matched G25 for time, weather, traffic and framing in all 16 views across Banasree, Old Dhaka, Gulshan and Hatirjheel. Native checks passed at 201 spawns and on both approaches to all 300 Local guide storefronts. Both Road 5 cameras completed all four conditions. The dry and rainy full-day tests slept at home and reloaded at 06:00 with Tk 862 and Tk 957 respectively.

### G26 packaged performance

All eight standard runs met the [profile budgets](#provisional-budgets-for-the-next-graphics-pass) on the 16 GiB Apple M4 at 1440 × 900. All 13,042 steps matched G19 and G25 outside frame time and peak memory. The separate [daylight recording](g26/replays.json) matched both earlier recordings over 1,577 steps. The table uses milliseconds for frame times and separates outdoor walking from driving.

| Profile and weather | Median | Route p95 | Foot p95 | Drive p95 | Longest | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 8.70 | 9.47 | 9.74 | 9.25 | 26.81 | 3,876 |
| High day | 13.18 | 14.31 | 14.57 | 14.23 | 31.80 | 3,932 |
| M4 sunset | 10.32 | 11.68 | 11.86 | 11.77 | 35.66 | 3,884 |
| High sunset | 16.60 | 18.77 | 18.35 | 19.91 | 47.95 | 3,942 |
| M4 night | 9.65 | 10.91 | 10.91 | 11.29 | 29.48 | 3,901 |
| High night | 15.61 | 17.61 | 17.51 | 18.01 | 37.60 | 3,936 |
| M4 monsoon | 8.65 | 10.93 | 11.69 | 9.23 | 26.25 | 3,961 |
| High monsoon | 14.15 | 20.00 | 20.18 | 20.01 | 25.34 | 3,991 |

Compared with [G25](#g25-packaged-performance), route p95 increased by 0.25–1.73 ms and peak memory rose by 43–54 MiB. High monsoon left 105 MiB under the 4,096 MiB limit. Of 12,522 measured intervals, 1,629 exceeded 16.67 ms. Five exceeded 33.33 ms, two walking and three driving. None exceeded 50 ms. High retained full effects in every standard run. The [performance records](g26/performance.csv) include separate thresholds for walking and driving.

With three CPU workers running throughout High monsoon, both repeats passed. Walking and driving p95 were 24.59 and 25.37 ms on the first run, then 26.86 and 25.38 ms on the second. Reduced effects engaged twice and four times respectively. Peak memory reached 4,046 and 4,019 MiB. The first run left only 50 MiB of headroom. Three intervals exceeded 33.33 ms on the first run and seven on the second. Neither run exceeded 50 ms. All packaged launches on the final build finished on the first attempt.

## G27 clothing

[Compare ten views of G26 and G27](g27/index.html). The High wardrobe replay produced the same set of 103 views as G26, including all 58 designs walking, seated and reaching. Each design retains its original wardrobe number and uses the shared skeleton. The native checks covered both meshes, the two edges of each scarf, the four weights at the middle of the saree knee and the overlap between the cloth and the ankles. The detailed meshes range from 26,272 to 38,108 triangles. Distant meshes range from 2,664 to 4,288.

[Watch the turn and crosswind](g27/turn.mp4). The camera holds the back view while the gust rises and falls. In the 1440 × 900 captures, the pale scarf on the right spanned pixels 1081–1149 at row 400 before the gust, 1087–1155 at its peak and 1081–1149 after it. These are the extents of pixels with all three colour channels above 115 in columns 1020–1209 of frames 40, 55 and 73. The scarf’s shoulder remains covered by the bob. The short hanging end keeps the movement small.

[Follow Rafi down the stairs and onto the rickshaw](g27/motion.mp4). All 146 logged records matched the G26 replay, including 15 named shots, 60 planted-foot samples, six shared grips and 40 passenger frames. The largest logged wrist error at the saucer was 0.006 cm. The passenger’s pelvis stayed at 58.8 cm above the local floor. These checks measure joints. They do not detect every possible cloth intersection.

[Watch the same steps in a saree](g27/saree.mp4). The final Mac build replayed both outfits with the same 146 records. At the longest step, the back of the hem follows the raised calf closely and the pattern stretches between the feet. In the sampled passenger frames, the gold border hangs above the footboard, and the hands stay above the lap. The video capture switched to reduced effects between frames 384 and 460, covering the counter and ride. The performance runs below used no video capture.

The [street comparison](g27/street-G27.jpg) uses 00:35.80 of the [daylight route](g27/replays.json). The recording matched G19 and G26 across 1,577 steps outside timing and memory. Camera, weather, time and traffic also matched G26 in all 16 G15 district views. Both native Road 5 cameras passed in all four conditions. The dry and rainy day tests reloaded at 06:00 with Tk 862 and Tk 957 respectively.

### G27 packaged performance

All eight Road 5 runs met the [profile budgets](#provisional-budgets-for-the-next-graphics-pass) at 1440 × 900 on the 16 GiB M4. The 13,042 steps matched G19 and G26 outside frame times and memory. The older differences against G1 remain in the driving checkpoints and moving traffic. Frame times below are in milliseconds. Foot p95 covers outdoor walking.

| Profile and light | Median | Route p95 | Foot p95 | Drive p95 | Longest frame | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 8.72 | 9.59 | 9.85 | 9.19 | 25.00 | 3,872 |
| High day | 13.21 | 14.39 | 14.64 | 14.30 | 31.30 | 3,936 |
| M4 sunset | 10.16 | 11.22 | 11.25 | 11.68 | 30.00 | 3,872 |
| High sunset | 16.70 | 19.00 | 18.51 | 19.96 | 36.79 | 3,961 |
| M4 night | 9.50 | 10.69 | 10.90 | 10.78 | 28.67 | 3,871 |
| High night | 15.52 | 17.48 | 17.41 | 17.81 | 35.54 | 3,931 |
| M4 monsoon | 8.53 | 9.20 | 9.22 | 8.96 | 20.55 | 3,862 |
| High monsoon | 14.22 | 20.07 | 20.17 | 20.16 | 30.44 | 3,991 |

Of 12,522 measured intervals, 1,665 exceeded 16.67 ms. Four walking and two driving intervals exceeded 33.33 ms. None exceeded 50 ms. High retained full effects and left 105 MiB of headroom in rain. See the [performance records](g27/performance.csv). These measurements and the daylight recording precede the additional saree option in the animation preview.

## G28 acting and movement

[Compare the two builds](g28/index.html) at normal speed, slow down to a quarter speed or advance one frame at a time. The [11-second replay](g28/motion.mp4) uses the same 15 marked shots as G27. The two clips share the route and camera. Resetting the stride on the first step changes which leg leads on the landing.

The M4 and High replays produced the same measurements at 1440 × 900. During the High video capture, the renderer switched to reduced effects at game frame 384 and restored them at 460, covering the handoff and ride. The timed runs below used separate launches without video capture.

| Shot | What the packaged game measured |
| --- | --- |
| Landing | The ankle stayed fixed to the logged precision of 0.001 cm over 19 consecutive intervals of support. The pelvis moved through 4.12 cm vertically. |
| Stairs | Both shoes took the load across 60 planted samples. The largest logged distance between the sole and tread target was 0.000 cm. |
| Shital Tea House | Both palms stayed level through six shared samples. The greatest distance from either hand’s grip point to the saucer centre was 0.006 cm. |
| Rickshaw | The passenger’s pelvis stayed 58.8 cm above the local floor in all 40 frames. |
| Dinner | The first speaker’s right wrist rose from 74 to 97 cm. The guest lifted their brows at frame 495 and reached the deepest nod at 504. On the reply the guest’s wrist reached 92 cm. The first speaker’s answering nod peaked at 552. |

The [dinner records](g28/dinner.csv) use game frames and include the settling time before the cut. Speech, brow lift and nod are animation controls. Wrist height comes from the evaluated hand joint. Each listener’s speech control stayed at zero throughout the other diner’s turn. The replay is silent. At the table the near edge partly hides the resting hands, so the lifted palm is easiest to see at 7.05 seconds.

The native checks covered starts, a curving walk, a stop, an immediate restart and an 85° pivot at 20, 30, 60 and 120 updates per second. They used both interior and street scales. Both Road 5 cameras passed under all four conditions. The dry and wet full days reloaded at 06:00 with Tk 862 and Tk 957 respectively. The 16 daylight and rain views in Banasree, Old Dhaka, Gulshan and Hatirjheel matched G27’s camera, time, weather and traffic records. The [daylight recording](g28/replays.json) matched G19, G25 and G27 across all 1,577 steps, including the camera and visible population.

### G28 packaged performance

All eight initial runs on the 16 GiB M4 met the [profile budgets](#provisional-budgets-for-the-next-graphics-pass). High retained full effects in the timed runs. Peak process memory reached 4,012 MiB in High monsoon. All 13,042 route steps matched G19, G25 and G27 outside timing and memory. The table gives milliseconds at 1440 × 900. Foot p95 covers outdoor walking.

| Profile and light | Median | Route p95 | Foot p95 | Drive p95 | Longest frame | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 8.97 | 10.82 | 11.09 | 10.43 | 90.16 | 3,904 |
| High day | 14.12 | 15.97 | 16.15 | 15.95 | 45.34 | 3,936 |
| M4 sunset | 10.66 | 12.47 | 12.47 | 12.87 | 36.09 | 3,912 |
| High sunset | 17.73 | 20.72 | 20.24 | 22.18 | 55.87 | 3,964 |
| M4 night | 9.87 | 11.68 | 11.85 | 11.82 | 26.11 | 3,890 |
| High night | 16.53 | 18.99 | 19.19 | 19.24 | 46.84 | 3,950 |
| M4 monsoon | 8.87 | 11.67 | 10.69 | 12.11 | 26.51 | 3,908 |
| High monsoon | 14.94 | 20.95 | 21.50 | 20.90 | 32.91 | 4,012 |

Of 12,522 intervals, 2,448 exceeded 16.67 ms. Six exceeded 33.33 ms, including four on foot and one driving. [Two frames exceeded 50 ms](g28/stalls.csv), one during the M4 daylight drive and one at the gate on High sunset. The first four runs overlapped with Python data tests. Estimated background CPU use across all eight ranged from 17% to 32%. This limits direct timing comparisons with G27.

The two High monsoon runs with three additional CPU workers stayed within budget. Walking p95 rose to 21.90 and 26.34 ms. Driving p95 reached 27.50 and 27.31 ms. Both runs switched to reduced effects, three times on the first pass and six times on the second. Across both runs, 1,144 intervals exceeded 16.67 ms and 24 exceeded 33.33 ms. Three outdoor walking frames exceeded 50 ms, with a maximum of 105.82 ms. Peak memory reached 4,059 MiB.

After the data tests finished, both daylight repeats and M4 sunset stayed within budget with no frame over 50 ms. The M4 daylight maximum fell to 29.60 ms. **High sunset exceeded the memory budget on repeat**, reaching 4,101 MiB. It switched to reduced effects once and recorded 55.81 ms on foot at the corner and 68.86 ms driving.

A third High sunset pass retained full effects and peaked at 3,962 MiB with 11% estimated background CPU use. The gate pause recurred at frame 270 (63.85 ms). The cause of the intermittent memory and timing spikes is unresolved. The [performance records](g28/performance.csv) include all 15 launches. None failed at startup.

## G29 vehicles

[Compare the fleet](g29/index.html) · [Watch the two-second ride](g29/ride.mp4) · [Reproduce the checks](../Unreal/README.md#g29-vehicles)

### How often each vehicle appears

The JICA Study Team counted **621,809 vehicle crossings** across 20 Dhaka screen line stations in 2014. The daily totals measure traffic passing the survey sites. One vehicle may cross more than one site. [JICA, Revised Strategic Transport Plan for Dhaka, Table 3.11](https://openjicareport.jica.go.jp/pdf/12268272_01.pdf#page=121)

[The game’s selection weights](../Unreal/Source/DhakaLife/Fleet.h) use the 564,587 crossings in eight groups that have a close visual match, 90.8% of the total. The remaining 57,222 include bicycles, non-motorized school vans, tempos, larger trucks and tankers. These historical citywide counts cannot tell us today's mix on any given block.

| Survey group | Daily crossings | Weight on routes ≥400 m | Game body | Distinct routes at 08:00 |
| --- | ---: | ---: | --- | ---: |
| Car | 145,055 | 25.69% | Sedan or hatchback | 2,855 |
| Rickshaw | 135,035 | 23.92% | Pedal rickshaw | 2,561 |
| CNG, Mishuk, auto | 100,279 | 17.76% | CNG | 2,010 |
| Motorcycle | 68,704 | 12.17% | Motorcycle | 1,269 |
| Microbus, jeep | 62,044 | 10.99% | Van or SUV | 1,161 |
| Regular, AC, staff and school buses | 28,385 | 5.03% | Six bus liveries | 441 |
| Pickup, small van | 24,032 | 4.26% | Delivery van | 471 |
| Taxi | 1,053 | 0.19% | Taxi | 9 |
| **Total** | **564,587** | **100%** | | **10,777** |

The survey does not separate sedans from hatchbacks or vans from SUVs. Each pair splits its group as evenly as possible, and bus paints rotate evenly. The four bus counts are 26,219, 410, 1,092 and 664. Below 400 map metres the existing bus restriction applies and the other seven groups share a denominator of 536,202. A stable route seed keeps the same vehicle when it comes back into view. School pickups, hired trips and scheduled player services have their own assignments.

[The native traffic test](../Unreal/Tests/Traffic.cpp) checks every slot in both distributions. The last column counts actual nearby ambient routes across 201 spawn points once per route, excluding school pickups. It includes short roads and reflects which vehicles were near the observer at 08:00. It is a snapshot, so its proportions differ from daily crossing weights.

### Board, ride, pass and park

- The packaged transport replay drove the sedan, paid Tk 63 for a rickshaw, boarded Line 1 for Tk 10 and stepped off. The wallet fell from Tk 2,500 to Tk 2,427. The [boarding frame](g29/board.jpg) shows the feet in the doorway.
- The [ride clip](g29/ride.mp4) covers 40 frames at 20 fps. The passenger's pelvis held at 58.8 cm as the wheels and pedals moved. The motion capture ran with reduced effects. Both painted bodies use the same saddle, bench, axles and collision shape.
- The [motorcycle pass](g29/pass.jpg) and [wet kerb](g29/park.jpg) show vehicle spacing. Native checks covered 124 rickshaw stands, 105 parking bays, wheel travel, steering, braking, indicators and reverse lamps. Three rays from the [driver’s eye](g29/driver.jpg) hit windscreen glass without crossing opaque trim. This inspection view leaves the normal driving camera unchanged. The mirror faces reflect a painted sky band and do not show live traffic.
- The Road 5 replay steers farther left when meeting oncoming traffic. The long day test yields at two junctions, chooses a line around the dry queue and gives the walker longer to get around stopped vehicles. These changes affect scripted inputs only. The sedan reached Hatirjheel in 37 game minutes in dry weather and 48 in rain. Both days restored the parked car and purchases after sleep and reload.

### G29 packaged performance

All eight 1440 × 900 Road 5 replays and both monsoon repeats met the frame-time and 4,096 MiB memory budgets. The [timing records](g29/performance.csv) include walking, driving, peak memory and estimated background load. Traffic and steering changed from G28, so these drives do not support a matched speed comparison.

| Driving p95 in ms | Day | Sunset | Night | Monsoon | Monsoon repeat |
| --- | ---: | ---: | ---: | ---: | ---: |
| M4 | 10.07 | 12.69 | 11.86 | 15.81 | 11.98 |
| High | 15.62 | 21.38 | 20.09 | 23.78 | 22.11 |

The first monsoon drives had three frames above 50 ms. M4 recorded 52.32 ms at frame 1117. High recorded 71.09 and 54.65 ms at frames 1326 and 1327, and switched to reduced effects twice during the route. Parts of the first series overlapped native tests and media conversion. On repeat, estimated background CPU fell from 17.6% to 5.9% on M4 and from 21.2% to 9.9% on High. The worst frames fell to 20.44 and 38.21 ms respectively. High kept full effects on the repeat. The cause of the intermittent stalls remains open.

## G30 monsoon and water

[See the profile comparison and motion clips](g30/index.html) · [Camera and water samples](g30/cameras.csv) · [Replay timings](g30/performance.csv) · [Reproduce the checks](../Unreal/README.md#g30-monsoon-and-water)

### Where the water lands

The inspection route includes the [G18 Old Dhaka evening view](g18-09-rain.jpg), Zindabahar Lane, Road 5, Gulshan, Hatirjheel and the [G25 crossing](g25/crossingRain-G25.jpg). The crossing uses the G14 Filter camera with normal traffic. The camera target on Zindabahar Lane measures 0 cm in dry weather and 16.30 cm during the storm. This is the game's drainage model. It does not measure street flooding in Dhaka. The narrow ochre contour marks the same 12 cm depth used for delivery access. On M4, the iron cover and the kerb still stand out against the blue water. At Hatirjheel the mirrored far bank gives way to a broken band of sky.

At the canopy, the falling drops start at the two outer scallops. The nearby stream count includes other buildings within the view's collection radius. Each shoe impact stays at its original ground position for 0.34 seconds as the walker moves on. The sedan draws spray from four contact patches, including in reverse. The effects leave the simulation's wet clothing, traction, delivery rules and save fields unchanged.

[Native checks](../Unreal/Tests/Banasree.cpp) cover the rain and dry routes, canopy outlets, shoe impact heights, wheel contact, kerb clearance and the tea purchase after reload. The [shared street test](../Unreal/Tests/Street.cpp) checks one moving sedan from a duplicated snapshot, then clears the spray when the next snapshot has no traffic. This is a local client test.

### G30 packaged performance

The first eight Mac replays matched G29 across **13,028 recorded frames**. The comparison included every CSV field except elapsed milliseconds and peak bytes. It covers replay state, traffic counts, people counts and camera transforms. These runs used a 16 GiB M4 at 1440 × 900. Walk includes outside stops and the return leg. Each cell gives walking and driving p95 in milliseconds.

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 | 10.41 / 9.80 | 12.06 / 12.20 | 12.03 / 12.46 | 13.12 / 14.08 |
| High | 15.35 / 14.89 | 19.55 / 21.15 | 19.48 / 19.40 | 21.91 / 21.93 |

All eight met their profile budgets. Peak memory reached 4,024 MiB. Neither first monsoon run exceeded 33.33 ms outdoors, though High exceeded 16.67 ms on 418 walking and 275 driving frames. High kept full effects throughout the standard runs. A 72.48 ms M4 night driving frame occurred during native checks. Those checks overlapped the night and rain series.

The first two High rain stress runs combined three background compression workers with native checks. Both entered reduced effects three times. The first had three outdoor stalls over 50 ms, all on foot, including 170.69 ms on the return. The second had one driving stall and one walking stall. The indoor counter also stalled on both runs, and dining took 151.38 ms on the second. The CSV separates walking and driving counts from route totals.

After the native tests ended, the M4 night repeat peaked at 18.04 ms while driving. Neither rain repeat had a frame over 33.33 ms. The High rain repeat measured 21.21 ms walking and 21.80 ms driving at p95, with no switches to reduced effects. The repeats used the updated client with the long-frame heel strike correction and online spray. The last build changed only the inspection view of the crossing. The gallery uses the G19 recording from the first build, cut at 15–23 seconds and 80–88 seconds. Its 1,786 frames matched the High timing replay except for the extra junction shot marker and performance measurements.

With just the three compression workers, the next two High rain runs recorded **zero frames over 50 ms**. Walking p95 was 25.34 and 26.26 ms, driving p95 was 25.26 and 24.15 ms. The worst intervals reached 47.17 and 38.43 ms. High switched to reduced effects seven and five times. Peak memory was 4,030 and 3,906 MiB. These runs met the budgets but still missed some 30 fps deadlines. The earlier stalls remain unexplained. All timed runs launched successfully.

## G31 interiors and night

[Walk to Shital Tea House after dark](g31/index.html) · [Fixed cameras](g31/cameras.csv) · [Frame times](g31/performance.csv) · [Reproduce the checks](../Unreal/README.md#g31-interiors-and-night)

### From the apartment to tea

In the [flat](g31/high-apartment.jpg), the three windows pick up a cool skyline. A separate light reaches across the [stair treads](g31/high-stairs.jpg). During a power cut the flat loses its local lights and the two original landing lights remain. The native check follows the lift through that cut.

At [Shital Tea House](g31/high-counter.jpg) the two shades nearest the clerk aim inwards. The till and the cup share the light while the shelves behind them fall into shade. Farther down Road 5, the [tables at Hotel Neelima](g31/high-dining.jpg) have their own pools of light. The [two diners](g31/high-supper.jpg) come from the separate G7 seated view at 19:00. The lights in the glass are painted into the panes.

On the night replay the player paid Tk 20, left the shop, visited the restaurant, drove home and parked. The camera takes longer to adjust on the way back into the street. The exposure change depends on elapsed frame time, the room and the light level. A passing headlamp cannot change the target. The native check reverses the transition midway and compares the response at 30 and 60 frames per second.

### Closing time

The ten inspection views matched across High and M4, including the camera, weather and traffic counts. At the shop and market the clock changes while the cameras stay fixed.

| Local time | Service | Pendant power | Shop light on the street |
| --- | --- | ---: | ---: |
| 21:50 | Last minute of service | 100% | 100% |
| 21:55 | Closed for four minutes | 50% | 56.5% |
| 21:59 | Closed for eight minutes | 0% | 13% |

The percentages describe the lighting controls at full night. The street retains a little light at the entrance. The [native test](../Unreal/Tests/Banasree.cpp) checks all 365 days including early openings, late festival closings, Friday prayers and iftar. The [capture test](../Unreal/capture-g31.py) rejects a camera shift, a missing stage of the fade or a shop still taking orders after hours.

### G31 packaged performance

The eight normal shoulder replays matched G30 on all **13,028 recorded frames** across both profiles. The comparison used every frame field except elapsed milliseconds and peak memory, including time of day, weather, camera transforms, traffic and people counts. The 16 GiB M4 ran at 1440 × 900. Each cell gives the 95th percentile in milliseconds for outdoor walking and driving respectively. Walking includes stops and the return leg.

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 | 10.62 / 9.82 | 12.43 / 12.78 | 12.47 / 13.44 | 12.88 / 14.08 |
| High | 15.48 / 15.19 | 20.90 / 23.18 | 18.63 / 19.74 | 23.44 / 22.62 |

All eight met their profile budgets. Peak memory reached 4,004 MiB. At night one M4 driving interval reached 42.23 ms. High had no outdoor intervals over 33.33 ms at night, though 416 walking and 220 driving intervals exceeded 16.67 ms. Neither night run had a stall over 50 ms.

The first High monsoon run had two consecutive intervals over 50 ms after leaving the tea shop. Frames 563 and 564 took 141.78 and 51.81 ms on the walk to the junction. The one interval of reduced effects occurred earlier, during the outdoor exchange.

Both High monsoon runs with three background compression workers met the profile budgets and missed individual 30 fps deadlines. The first run had two stalls over 50 ms on foot and two driving. The second had three on foot, one driving and one in the apartment. The longest was 143.34 ms on the walk to the car. High switched to reduced effects four and three times respectively.

| High monsoon | Walk p95 | Drive p95 | Peak memory | Estimated background CPU |
| --- | ---: | ---: | ---: | ---: |
| First run | 23.44 ms | 22.62 ms | 4,004 MiB | 9.64% |
| Three workers · first | 27.76 ms | 28.04 ms | 3,894 MiB | 40.46% |
| Three workers · second | 29.43 ms | 29.23 ms | 3,914 MiB | 41.88% |
| Repeat without workers | 23.50 ms | 24.40 ms | 4,000 MiB | 10.47% |

On the repeat without workers, the two stalls by the shop did not recur. One interval reached 52.27 ms on the return walk at frame 1567. High switched to reduced effects twice. All timed runs launched successfully. The cause of the intermittent monsoon stalls remains open.

The [36-second clip](g31/tea.mp4) follows the High shoulder replay at its scripted pace. Entry is at 25.25 seconds and exit at 31.25 seconds. The existing scene cut remains at each doorway. After stepping outside the player turns towards the junction, where the crowd briefly obscures the traffic. All 1,576 frames in the full recording matched the High night timing run apart from the additional junction marker, recording step duration and performance measurements. The 24 G7 room views also matched their previous camera positions, times, prompts and seats.

## G32 crowd composition

[Watch the school rush and evening adda](g32/index.html) · [Camera records](g32/cameras.csv) · [Walking and driving results](g32/performance.csv) · [Reproduce the checks](../Unreal/README.md#g32-crowd-composition)

The [12-second film](g32/crowd.mp4) uses two fixed inspection cameras in the packaged Mac game. Each take starts after one second of warmup and follows six seconds of normal play at 20 recorded frames per second. Both participants were present in each of the 240 recorded frames. The High profile switched to reduced effects during frame capture. The separate timed shoulder runs below did not record video.

* **Banasree, 07:40.** Follow the pupils in white and blue. Passing adults briefly hide one or both uniforms. The striped crossing stays visible to the right. The pair reach the foreground near the end of the take.
* **Old Dhaka, 18:20.** The friends stand to the left of the shop. A passerby in red briefly overlaps the saucer on the approach. At nine seconds the cup and both hands are visible against the dark doorway. The head passing in front still covers part of the seller’s arm.

The 12 dry and 12 rainy G17 views matched the previous package on camera, clock, rain and traffic count. The [comparison](g32/index.html) includes the school, a Gulshan office, the Old Dhaka tea counter and a Hatirjheel walk. Heavy rain still cancels the walk.

### G32 path and attendance checks

The fitted population of ambient groups stayed at 103 school pairs, 183 office pairs, 1,794 guards, 79 tea gatherings, 428 cricket games and 360 evening walks. These are possible locations. The existing schedules, weather, stock and available space determine who appears.

The [street tests](../Unreal/Tests/StreetLife.cpp) sampled all 725 walking and tea pairs at 41 points in both dry and wet conditions, independently of the schedule. The centre of each moving pair followed the same outward leg, pause and return. Each member stayed on paving within the original strip, including the clearance around the body. Tea drinkers stayed more than 0.49 world units from the handoff. The test also checks that no one talks through a sip.

The native suite checked 201 spawns, both approaches to all 300 Local guide entrances, traffic, saves and the shared street. Both the dry and rainy full-day trips passed through the next morning’s reload. Resident visits, transport routes and shop attendance still come from the simulation. No new people enter the simulation through these groups.

### G32 packaged performance

All eight normal shoulder replays matched G31 across **13,028 frames** on every recorded field except frame time and peak memory. This includes people and vehicle counts, weather, clock and camera transforms. The comparison measures counts and camera motion. It cannot certify that every individual was visible.

The 16 GiB M4 ran at 1440 × 900. Each entry gives the 95th percentile in milliseconds for outdoor walking and driving respectively. Walking includes stops and the return leg.

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 | 10.44 / 9.78 | 11.88 / 12.02 | 11.44 / 11.50 | 11.83 / 12.06 |
| High | 15.32 / 14.90 | 19.29 / 21.11 | 18.48 / 19.51 | 22.41 / 22.54 |

All eight met the existing profile budgets. Peak memory reached 4,010 MiB. There were no intervals over 50 ms in these runs. Outdoors, one M4 sunset interval reached 34.84 ms on foot and 1,875 intervals across the two profiles exceeded 16.67 ms. High kept full effects throughout the standard timed runs.

| High monsoon | Walk p95 | Drive p95 | Peak memory | Reduced effects intervals | Estimated background CPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| First run | 22.41 ms | 22.54 ms | 4,010 MiB | 0 | 5.56% |
| Three workers · first | 26.06 ms | 24.05 ms | 3,943 MiB | 7 | 34.65% |
| Three workers · second | 25.94 ms | 24.26 ms | 4,003 MiB | 8 | 35.00% |
| Repeat without workers | 22.81 ms | 23.16 ms | 4,003 MiB | 0 | 12.33% |

Both loaded runs and the repeat met their budgets. The loaded runs missed six and four outdoor 30 fps deadlines respectively. The longest frame took 41.89 ms on the return walk. The final repeat missed one deadline while driving. All eleven timed runs launched successfully. The longer stalls seen in earlier builds did not recur in this sample. Their cause remains unresolved.

## G33 camera and composition

[Compare both shoulders with the HUD on or off](g33/index.html) · [Camera checkpoints](g33/cameras.csv) · [Performance data](g33/performance.csv) · [Replay instructions](../Unreal/README.md#g33-camera-and-composition)

The apartment door, a crowded pavement and the return from the car test three different kinds of clearance. A wall sets a hard limit on the camera arm. A near miss starts to shorten it in advance. The view can centre itself around a post without changing the shoulder selected with **C**. An umbrella now folds according to the distance from the lens to the canopy at the actual wrist pose. Its owner’s head still limits the camera arm.

The street camera turns close to the vehicle and pulls back as it lines up for the drive. Parking reverses that order. The move lasts 0.95 seconds of game input. In the first packaged pass, the driving flag switched off while the camera was still under a tree. Leaves filled the foreground for several frames. The final build uses the moving camera pivot to keep the car visible through the branches.

### G33 checks in play

The [native route](../Unreal/Tests/Banasree.cpp) checks both shoulders at the handoff and opens dialogue with **T** in daylight and rain. It projects the speaker’s head into the open area beside the action sheet and closes the conversation with **Esc**. The player’s position, yaw, zoom and selected shoulder must all match the starting values. Other checks cover the moving lift, the flat door, a post, a passing head, a shoulder swap and the short turn across the 180° boundary at 30 and 60 updates per second.

The city tests covered 201 spawns and 600 approaches to the Local guide storefronts. Walking and driving passed in Banasree, Old Dhaka, Gulshan and Hatirjheel in daylight and rain. The dry and rainy day trips both reached the next morning’s reload. Traffic and shared street tests passed. These checks leave camera comfort, recognition of a familiar resident and finding the stall without prompts to human playtesting.

### G33 replay method

The High recordings follow the G19 route at 1440 × 900. Each holds one shoulder all the way home. The windscreen cut in G19 would hide the transition into the car, so these recordings keep the playable view. The two driver checkpoints retain their original times. The short review films use the same simulation times as the full recordings. Performance measurements use separate launches with the original timed shoulder script and its inspection view.

The Mac package used the city archive and cooked assets from the first successful G33 package. The follow-up cook hit the storage limit in Unreal’s cache. Xcode staged and packaged the updated executable against the same assets. Both application signatures verified. SHA-256 matched for the city and every package data file.

All **16 recordings** finished the purchase, drive and return. Across 26,056 recorded steps, showing the HUD left every logged camera, route, weather, traffic and character-count field unchanged. Between shoulders, 4,942 of 6,514 paired steps changed camera position and 193 changed the number of characters submitted to the renderer. The street coordinates, navigation yaw, zoom, clock, weather and vehicle counts matched. The logs measure draw counts, not individual visibility.

The largest step between camera positions in the first second after parking fell from **3.90 to 1.19 street units** in daylight on the left shoulder. On the right it was 0.80. The G32 recording used the left shoulder for the return. The comparison includes the initial change of mode and the ten walking steps that follow. It measures movement between scripted samples, independently of how fast Metal renders them.

At the left-shoulder gate checkpoint in rain, the red umbrella briefly covers part of the shop sign. At the handoff the shaft passes beside the customer, clear of the cup. The shop name is easier to read from the other shoulder. A fast manual turn or an obstruction that appears inside the camera path can still force an immediate correction.

### G33 packaged performance

All eight standard runs and the three High monsoon repeats launched and met the existing profile budgets on the 16 GiB M4. Peak process memory was 4,031 MiB across the eleven runs. Compared with G32, all 13,028 standard steps matched on route, clock, weather and vehicle counts. Camera position changed on 7,068 steps. The visible character count changed on 68.

The figures below give outdoor walking and driving p95 in milliseconds. The [full table](g33/performance.csv) also gives medians, maxima, samples over 16.67 ms, 33.33 ms and 50 ms, reduced effects and estimated background CPU use.

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 | 12.46 / 10.25 | 14.11 / 14.51 | 16.40 / 15.72 | 15.14 / 14.23 |
| High | 19.45 / 22.18 | 22.29 / 22.46 | 22.47 / 22.41 | 23.61 / 24.55 |

Of 9,412 outdoor intervals, 3,011 exceeded 16.67 ms, 25 exceeded 33.33 ms and six exceeded 50 ms. Two adjacent M4 monsoon frames at the corner reached 131 and 120 ms. A seventh stall, indoors at night on High, lasted 137 ms. High switched to reduced effects once each during daylight, sunset and night and twice in rain. These runs showed more stalls than the G32 sample. The camera, rendered workload and background CPU use all varied, so the comparison cannot isolate the cause.

| High monsoon | Walk p95 | Drive p95 | Over 50 ms on foot / driving | Reduced effects intervals | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Standard | 23.61 | 24.55 | 0 / 0 | 2 | 4,010 |
| Three workers · first | 28.74 | 25.25 | 2 / 0 | 4 | 4,001 |
| Three workers · second | 26.69 | 24.50 | 1 / 1 | 3 | 3,977 |
| Repeat without workers | 23.88 | 23.72 | 0 / 2 | 2 | 4,031 |

The longest interval was **188.28 ms** on driving frame 1,481 of the second loaded run. Two driving frames exceeded 50 ms again after the workers stopped. The profile budgets allow these spikes. Stable 30 fps throughout the trip remains unverified.

## G34 neighbourhood rollout

[Try the eight streets](g34/index.html) · [Matched cameras](g34/cameras.csv) · [Reproduce the checks](../Unreal/README.md#g34-neighbourhood-rollout)

The [native survey](../Unreal/Tests/Native.cpp) drew district fittings on **125,977 buildings across all 150 neighbourhoods**. This counts each building once from the rear, where every profile has a free bay. The test also samples the front and both sides, includes the Local guide buildings, checks the vertical bounds and verifies that the distant view drops the extra meshes. The count describes the city inventory. A player sees only the nearby, exposed walls.

The city bake produced the same district records as G33, including the site and building hashes for all 150 districts. The renderer shares ten new meshes. Flowers on the hedges and brass lilies on the wave rails use the same bounds as before. The street survey found 1,850 hedge planters and 85 lake rails. Walking past each in both directions still worked.

### G34 entrances and routes

The first daylight view showed the flower box at Shital Tea House cutting into the striped canopy. Comparing the bottom of each fitting with the highest part of the canvas flagged 117 potential overlaps. The final pass raised movable fittings and omitted fixed displays when the rail was too low. All 88 remaining front displays on Local guide buildings cleared the canvas. The sign, handoff and door positions stayed fixed.

The city checks passed at all 201 spawns, all 450 apartment entrances and both approaches to the 300 Local guide storefronts. Both Road 5 cameras completed the Tk 20 purchase, drive, park and reload in all four conditions. Walking and driving also passed in Banasree, Old Dhaka, Gulshan and Hatirjheel in dry weather and rain. Both full-day trips reloaded at 06:00 with Tk 862 after the dry trip and Tk 957 after the wet one.

### G34 Mac build

The Unreal editor and game targets compiled. The Zen cache refused the cook with an insufficient storage error. Xcode staged the new executable and city archive with the existing cooked packages. The package files matched G33 by SHA-256. Both app signatures verified and both copies of the city archive matched the new bake.

The [16 camera records](g34/cameras.csv) matched across G33 High, G34 High and G34 M4, including time, rain, vehicle count, position and direction. The [eight-view test](g34/index.html) shuffles one daylight and one rainy view of each district. A scripted browser test exercised all eight answers, scoring, replay and the build switch at widths of 390 and 1,440 pixels. Unaided recognition still needs human players.

### G34 packaged performance

At 1440 × 900 on the 16 GiB M4, all eight standard runs met the existing profile budgets. Peak process memory reached 4,031 MiB. Across 13,028 steps, all replay fields except frame time and peak memory matched G33, including the camera, clock, weather, traffic and visible character counts. One earlier M4 sunset launch exited with SIGSEGV before producing a game log, before the canopy correction. The final sunset run completed.

The table gives outdoor walking and driving p95 in milliseconds. The [per-leg measurements](g34/performance.csv) include medians, peaks, threshold counts, memory, reduced effects and estimated background CPU use.

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 | 19.36 / 16.52 | 15.12 / 13.68 | 14.76 / 12.57 | 12.44 / 14.65 |
| High | 17.87 / 17.02 | 24.19 / 24.14 | 20.13 / 20.92 | 24.89 / 24.44 |

Of 9,412 outdoor intervals, 2,731 exceeded 16.67 ms, nine exceeded 33.33 ms and four exceeded 50 ms. All four stalls were on the return walk. Three consecutive M4 daylight frames took 70, 94 and 81 ms while native tests and photo export overlapped the run. One High monsoon frame took 53 ms. High switched to reduced effects three times at sunset and six times in rain.

The isolated M4 daylight repeat had no stalls. Walking and driving p95 were 13.38 and 11.16 ms, with estimated background CPU use at 7%, down from 19%. This repeat cannot isolate the source of the earlier stalls.

Both High monsoon runs with three background compression workers met the profile budgets. Peak memory was 4,041 MiB. The first run had 13 stalls over 50 ms, including 11 during the drive. The second had five stalls, including a **199 ms driving frame**. Walking and driving p95 were 28.35 / 35.96 ms on the first run and 26.55 / 25.93 ms on the second. Keep monsoon driving under load in the G35 review.

## G35 final polish

[Watch G19 and both G35 profiles](g35/index.html) · [Camera checkpoints](g35/checkpoints.csv) · [Frame times](g35/performance.csv) · [Package hashes](g35/builds.json) · [Reproduce the checks](../Unreal/README.md#g35-final-polish)

### The trip to Hatirjheel

The dry and rainy [full-day trips](../Unreal/Tests/Day.cpp) both passed. After buying tea for Tk 20, the player exchanged numbers, parked at the lake, had dinner with the guest, bought groceries and returned home. Reloading at 06:00 restored the parked sedan, contact and dinner record, pantry and wallet. The player had Tk 862 after the dry trip and Tk 957 after the wet one. New solo and household saves also passed the [native checks](../Unreal/Tests/Native.cpp).

The busiest driving step used to request **nine new road meshes at once**. Each also needs a collision surface in Unreal. With a four-unit look ahead, both trips prepared 93 tiles one at a time. Neither drive needed another tile on demand. With preparation disabled the same trips requested 92 tiles each, so one speculative tile went unused. The logged events and final rainy save matched. This test counts mesh builds in native code. It cannot attribute a specific Metal frame stall to collision work.

### Citywide checks

The G34 side displays could share a window with a roller shutter. Checking the projected bounds of both fittings on the wall found 257,820 potential intersections across the two viewing directions. A display now reserves the two bays on its half of the first row. The [new survey](../Unreal/Tests/Native.cpp) checked all **266,270 side displays** and found zero shutter overlaps. All 17,980 double displays used two distinct finishes from the same district kit. These are geometric checks from both sides of each lot, so a display can be counted even if a neighbouring wall hides it in play.

All 201 spawns, 450 apartment entrances and 600 approaches to the 300 Local guide storefronts passed. Across the spawns the sampled street models fell from 10.84 million triangles in G34 to 10.63 million with the revised distance calculation. The full-detail reference stayed at 44.44 million. The survey counts selected scenery meshes, excluding people and roads.

Walks and drives in daylight and rain passed in Banasree, Old Dhaka, Gulshan and Hatirjheel. All [16 district camera records](g34/cameras.csv) matched between G34 High, G35 M4 and G35 High, including clock, rain, traffic, position and direction. Traffic, street groups and shared city tests passed.

### G35 packaged performance

The Mac game and editor targets compiled. Xcode staged and signed the updated executable with the existing cooked packages and city archive. Both application signatures verified. The package data and city matched the prior build by SHA-256. The Mac had limited disk space. An initial movie export ran out of space copying JPEGs after the game finished. The [recorder](../Unreal/capture-g35.py) now feeds completed frames directly to FFmpeg and removes the temporary JPEGs as it goes. It checks the frame schedule against the completed replay. Its resource guards stopped one M4 daylight HUD take and both initial sunset takes. All three retries finished. These interruptions were confined to recording.

The table gives **walking / driving p95 in milliseconds** at 1440 × 900 on a 16 GiB Apple M4. M4 uses 75% scene resolution and High uses 100%. All eight standard launches finished within the [profile budgets](#provisional-budgets-for-the-next-graphics-pass). The 13,028 standard steps matched G34 on every logged field except timing and peak memory. Standard runs peaked at 3,863 MiB on M4 and 4,024 MiB on High. The separate M4 rain repeat reached 3,896 MiB. High entered reduced effects once in rain. M4 uses reduced effects throughout.

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 | 10.91 / 10.35 | 13.43 / 11.78 | 11.47 / 10.92 | 12.36 / 10.63 |
| High | 16.00 / 14.24 | 19.93 / 23.21 | 18.11 / 19.45 | 23.71 / 23.45 |

Compared with the [G34 runs](g34/performance.csv), whole-route p95 fell in all eight conditions. Median frame time also fell in seven. The exception was High rain, where the median rose from 14.55 to 15.84 ms while p95 fell from 24.17 to 23.32 ms. High spent fewer intervals with reduced effects in that run. Background CPU use varied between builds, especially in M4 daylight.

Of 4,706 outdoor intervals per profile, M4 exceeded 16.67 ms 30 times and 33.33 ms twice. High exceeded those thresholds 1,638 and five times respectively. The only standard frame above 50 ms was **64.98 ms** while driving in M4 rain at frame 1,026. An isolated repeat peaked at 18.99 ms with estimated background CPU use down from 13.43% to 6.67%. The [full table](g35/performance.csv) includes route and leg medians, p95, maxima, threshold counts and host load. All eleven timing launches succeeded on the first attempt.

| High monsoon | Walk p95 | Drive p95 | Over 50 ms on foot / driving | Reduced effects intervals | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Standard | 23.71 | 23.45 | 0 / 0 | 1 | 4,024 |
| Three workers · first | 25.69 | 26.17 | 2 / 0 | 5 | 3,880 |
| Three workers · second | 26.94 | 22.66 | 0 / 0 | 6 | 3,944 |

Two frames on the approach to the car took **135.65 and 94.24 ms** in the first loaded pass. The repeat had no stalls above 50 ms. Neither drive stalled under load, compared with 11 and one driving stalls in G34. Estimated background CPU use was also lower at 37% and 38%, compared with 44% and 40% in G34. The number of switches to reduced effects increased under load. These runs cannot isolate the effect of the renderer changes or establish uninterrupted 30 fps.

### G35 footage and player feedback

[Watch G19 High beside G35 M4 and High](g35/index.html) in daylight, sunset, night and rain. Each film shows six four-second scenes at scripted speed. The [checkpoint table](g35/checkpoints.csv) gives the event times in the original recordings. G19 took one more walking step at the corner in daylight and six more at night. Each cut therefore starts two seconds before its own event. Of 52 checkpoints, camera positions changed at 22 and traffic counts at 23 since G19. Both G35 profiles matched each other across all 6,514 steps apart from profile, render scale and peak memory. These films show how the trip changed across the full graphics pass. The [package hashes](g35/builds.json) identify the builds.

At the gate, the G19 trees have rounded crowns with a largely unbroken pavement below. On both G35 profiles, gaps between branches let light through onto paving repairs and drains. At sunset both builds frame the cup against the teal screen. At night the shop sign lights up and pedestrians pass in front of the counter. The outdoor handoff is absent from the night cut in all three views. At the rainy junction the player’s head covers less of the crossing, but passing umbrellas still hide the upper part of the view. In the Old Dhaka captures, umbrellas can obscure the stall fronts under the awnings.

The [M4 drive](g35/hud-day.jpg) keeps the road between the speed prompt and minimap. In the [High handoff](g35/hud-rain.jpg), the Enter and Talk prompts sit below the saucer and both faces. These are checks of the recorded game. The playtest form under the films downloads notes locally. A browser test checked playback, scene changes, weather, profile views and the notes download at widths of 390 and 1,440 pixels.

| Profile | Player feedback still needed |
| --- | --- |
| M4 | No player reports yet. Check whether a player can find the tea stall without prompts and follow the turn past the trees. |
| High | No player reports yet. Check recognition of a familiar resident in rain and whether a pause or umbrella hides a turn. |

On both profiles, try the [eight street views](g34/index.html) before revealing their names. Recognition and navigation remain open until players try them.
