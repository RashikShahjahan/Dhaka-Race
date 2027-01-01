# G39 · Road 5 utilities and planting

[Roadmap](../../ROADMAP.md#graphics-roadmap) · [Repeat the checks](../../Unreal/README.md#g39-utilities-and-planting) · [Cameras](cameras.csv) · [Package hashes](builds.json)

[![Western transformer, service line and branch above the screened stair](high-day-01.jpg)](high-day-01.jpg)

## What to look for

On the residential side, follow the western pole up to the line that supplies the tiled gate. A clamp takes a shorter branch to the screened stair. The eastern pole supplies the planted grille. Between 46 and 71 m the frontage stays open. The tea side retains its uninterrupted view of the scalloped awning.

Look for the groups of three, four and two meters as you walk east. Each has a rain hood, conduit, old paper and streaks down the plaster. The [service layout](../../Unreal/Source/DhakaLife/Utilities.h) uses the G36 gate faces and the two existing pole bases. The [renderer](../../Unreal/Source/DhakaLife/World.cpp) builds two exterior meshes, one for lines and brackets and one for closer wall details.

A banyan covers the pots opposite Shital. The flowering krishnachura spreads over the waiting area. A slimmer mahogany and a smaller bakul open the view towards the eastern pole. The four trees use the existing trunk sites. These changes are confined to the Road 5 pilot.

## From the transformer to the tea stall

The original views use the same executable with the G39 artwork disabled. Only the two meter close-ups (03 and 06) hide nearby walkers and their props. Both lenses sit in the walking strip. The other ten views keep the normal crowd. Follow the lines from their crossarms to the wall brackets. The gap in the middle lets you see the balconies and sky between the houses.

| High · daylight | Original | G39 |
| --- | --- | --- |
| Stair branch | [![Bundle above the stair](high-originalday-02.jpg)](high-originalday-02.jpg) | [![Cable running down to the stair bracket](high-day-02.jpg)](high-day-02.jpg) |
| Open stretch | [![Through wires in front of the balconies](high-originalday-05.jpg)](high-originalday-05.jpg) | [![Opening above the green gate](high-day-05.jpg)](high-day-05.jpg) |
| Planted grille | [![The original tree by the garden](high-originalday-07.jpg)](high-originalday-07.jpg) | [![Banyan and the eastern service at the grille](high-day-07.jpg)](high-day-07.jpg) |
| Eastern pole | [![Branches behind the old span](high-originalday-10.jpg)](high-originalday-10.jpg) | [![Pole between the two smaller crowns](high-day-10.jpg)](high-day-10.jpg) |

| Detail | High · day | High · rain | M4 · rain |
| --- | --- | --- | --- |
| Western pole | [Crossarm](high-day-01.jpg) | [Transformer](high-rain-01.jpg) | [Transformer](m4-rain-01.jpg) |
| Stair | [Branch](high-day-02.jpg) | [Splice](high-rain-02.jpg) | [Splice](m4-rain-02.jpg) |
| Tiled gate | [Meters](high-day-03.jpg) | [Meters](high-rain-03.jpg) | [Meters](m4-rain-03.jpg) |
| Roofline | [Gate building](high-day-04.jpg) | [Roof](high-rain-04.jpg) | [Roof](m4-rain-04.jpg) |
| Open stretch | [Gate and shop](high-day-05.jpg) | [Shop sign](high-rain-05.jpg) | [Shop sign](m4-rain-05.jpg) |
| Garden wall | [Torn bills](high-day-06.jpg) | [Drip marks](high-rain-06.jpg) | [Drip marks](m4-rain-06.jpg) |
| Garden shade | [Grille](high-day-07.jpg) | [Pots](high-rain-07.jpg) | [Pots](m4-rain-07.jpg) |
| Tea counter | [Sign](high-day-08.jpg) | [Awning](high-rain-08.jpg) | [Awning](m4-rain-08.jpg) |
| Waiting area | [Queue](high-day-09.jpg) | [Umbrellas](high-rain-09.jpg) | [Umbrellas](m4-rain-09.jpg) |
| Eastern pole | [Service](high-day-10.jpg) | [Crossarm](high-rain-10.jpg) | [Crossarm](m4-rain-10.jpg) |

## From the sedan

Watch the [daylight drive](day-drive.mp4) (18.1 s) and [monsoon drive](rain-drive.mp4) (27.9 s). These High recordings switch from the windshield to the chase camera. The stills below keep the lower viewpoint for both approaches.

| High · monsoon | Original | G39 |
| --- | --- | --- |
| East | [![Original eastbound view](high-originalrain-11.jpg)](high-originalrain-11.jpg) | [![Eastbound view towards the tea stall](high-rain-11.jpg)](high-rain-11.jpg) |
| West | [![Original westbound view](high-originalrain-12.jpg)](high-originalrain-12.jpg) | [![Westbound view towards the junction](high-rain-12.jpg)](high-rain-12.jpg) |

Compare the daylight approaches on High [east](high-day-11.jpg) and [west](high-day-12.jpg), then on M4 in [daylight east](m4-day-11.jpg), [daylight west](m4-day-12.jpg), [rain east](m4-rain-11.jpg) and [rain west](m4-rain-12.jpg).

I reviewed 20 evenly spaced frames per drive alongside the windshield pairs. At Shital the two crowns briefly fill the top of the chase view. Gaps reopen before the junction. I could still see the car, the lane and cross traffic in the sampled approaches. Umbrellas crowd the kerbs in rain. I saw no repeating canopy tunnel or new obstruction from the service lines. Continuous visibility and the time a player has to react still need a driving test.

These silent 960 × 600 clips follow the scripted clock at 20 fps. The [G35 recorder](../../Unreal/capture-g35.py) ran separately from timing. After accounting for its extra junction shot and step durations, all 1,576 daylight and 1,786 monsoon rows matched their timed runs on every field except timing and peak memory.

## Native evidence

The tests used the existing [G38 city archive](../g38/builds.json). Its SHA-256 was unchanged. The standalone C++ test executables were compiled with Apple Clang in C++20 mode with warnings treated as errors.

- The [geometry test](../../Unreal/Tests/Banasree.cpp) found two pole attachments and one branch at a vertex of the western run. Cable centrelines cleared the sampled building and tree triangles at all three detail levels. A first attempt intersected a narrow tree at 105 m. Switching to the higher crown of a mahogany cleared the run.
- Vertical rays above the pots and waiting area hit canopy geometry at every level. From 42 sedan positions in each direction, the tested geometry left a clear ray to a simulated tail lamp 22 m ahead. These tests do not measure rendered shadows, moving foliage, the full width of the cables or recognition in traffic.
- The native comparison of 12,375 road tiles, 4,414,504 triangles and 612,279 static footprints matched [G38](../g38/README.md#verification). The stream of road vertices, indices, obstacle bounds and ramp records gave SHA-256 `b591014ff3463ec83c79f93b906da4bf59cdfa0e3869925a38e65ea003a79251`.
- Both rainy approaches passed walking, crossing, boarding, parking and entry checks. The city suite checked 201 spawns, 450 apartment entrances and 600 guide-shop approaches. The ordinary day reached the next morning and reloaded in both dry and wet weather.
- All 82 Python tests passed, including the comparison gallery test with simulated logs and both city rebakes.

### Replay comparison

A local trace linked separately to the G38 and G39 native objects compared the shoulder route with performance mode on and off. All 21 fields from frame number through vertical field of view matched at the precision used by the G1 recorder. The eight runs covered 13,028 recorded steps, excluding the quit tick.

| Native steps per mode | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| G38 and G39 | 1,576 | 1,576 | 1,576 | 1,786 |

The G38 native and packaged cameras differed by up to 0.9433 world units on one axis. Some frames differed by one moving vehicle or one drawn character. The comparison below uses packaged recordings on both sides.

## Packaged verification

The incremental Mac Development build replaced the executable in the staged G38 package. Both the staged app and the local app passed strict signature checks. Their executable hashes matched. The [city archive and five cooked files](builds.json) kept their G38 hashes.

The two profiles produced 96 images at 1440 × 900. The [24 camera and lighting records](cameras.csv) matched across profiles and with the artwork disabled, including traffic counts. The gallery above includes selected JPEGs from those captures.

In daylight and monsoon rain the stair branch ends above the vent strip, the roofline stays clear and the old bundle no longer runs across the open stretch. The eastern coil sits among leaves, with the incoming line visible against the brick. No service line crossed the scalloped awning or the Shital sign in the views I checked. Umbrellas sometimes cover the lower cabinets and shop counter in the street views. The two cabinet studies show all four dials at the tiled gate and both at the grille.

**Startup issue.** The final M4 rain gallery and an earlier High daylight gallery each needed one relaunch after an exit with signal 11 before the first log message. Both macOS reports show Unreal's memory tracker in `FLLMTracker::PopTag` during application startup. The same stack appears in an older crash report. The cause remains open.

### Road 5 performance

All eight standard runs and two loaded repeats met the [profile budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass) on a 16 GB Apple M4 at 1440 × 900. The standard runs matched G38 on all 13,028 rows of the packaged replay, excluding only frame time and peak memory. Both loaded runs matched the same 1,786 High monsoon steps. The comparison used the recorded CSVs, independent of screenshot availability.

The table shows whole-route p95 frame time in milliseconds and the highest reported memory use across the four runs. Compare [G38](../g38/performance.csv) and [G39](performance.csv) for separate walking and driving times, counts above 16.67, 33.33 and 50 ms, and estimated background CPU use. M4 rendered at 75% and High at 100%.

| Profile | Day | Sunset | Night | Monsoon | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| M4 · G38 | 16.12 | 15.14 | 13.55 | 14.77 | 3,955 |
| M4 · G39 | 9.79 | 18.98 | 13.18 | 13.19 | 3,956 |
| High · G38 | 16.27 | 22.22 | 21.08 | 24.06 | 3,985 |
| High · G39 | 15.03 | 20.68 | 19.25 | 26.34 | 3,951 |

M4 sunset driving p95 rose from 13.62 ms to 26.74 ms. A separate repeat matched all 1,576 G38 steps and met budget with 13.39 ms driving p95 and 14.71 ms route p95. Estimated background CPU fell from 21% to 8%. That repeat had one 51 ms frame at the gate. The table retains the first run and the CSVs include both.

The standard runs had [four frames above 50 ms](stalls.csv), compared with [19 in G38](../g38/stalls.csv). The longest was 76 ms at the gate on High at night. High monsoon had three such frames, at the counter, during dinner and while driving. The two large G38 monsoon stalls at frames 922 and 1417 stayed below 19 ms in all three G39 monsoon runs on High. Background load varied across the runs, so these differences cannot isolate the cost of the new artwork.

### High monsoon with three CPU workers

| Run | Walk / drive p95 (ms) | Route p95 (ms) | Frames above 50 ms | Peak MiB | Background CPU | Reduced effects intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First | 25.72 / 24.95 | 24.92 | 0 | 3,673 | 35% | 6 |
| Second | 30.94 / 24.26 | 29.12 | 6 | 3,892 | 46% | 4 |

In the second run, two stalls occurred in the apartment, two at the gate and one at the corner. The longest was 62 ms while driving. G38's two loaded runs had two stalls and one respectively. Intermittent stalls remain open.

**Player review remains open.** Can a driver see the turn, crossing and vehicles ahead through the rain? Can someone on foot identify Shital across the street and find the same apartment gate on the return walk? Record the direction and location of any obstruction or distracting repetition.
