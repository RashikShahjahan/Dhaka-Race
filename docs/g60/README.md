# G60 · Package and report

[Watch Road 5 and inspect individual runs](index.html) · [Build hashes](builds.json) · [Repeat the checks](../../Unreal/README.md#g60-package-and-report)

**All 18 budget runs passed.** The closest call was High night at 4,095.38 MiB, just 0.62 MiB below the limit. The longest pause was 151.18 ms on the walk to the car in loaded rain. The results support the release budgets. They do not establish uninterrupted 30 fps. Human recognition, wayfinding and language judgments remain untested.

## Packaged performance

[Every interval](intervals.csv) · [Run and leg statistics](performance.csv) · [Individual stages](legs.csv) · [All stalls](stalls.csv) · [Replay hashes](replay.csv)

Mac Development on a 16 GiB Apple M4 at 1440 × 900. M4 renders at 75% with reduced effects. High starts at 100% with full effects. The figures show **first / repeat**, in separate processes. Neither screenshots nor engine profiling ran during these tests. Three compression workers stayed active between the two loaded runs. The [limits](../banasree.md#provisional-budgets-for-the-next-graphics-pass) apply per run, with no averaging across weather or repeats.

| Profile | Route median limit | Route and drive p95 limit, each | Peak process limit |
| --- | ---: | ---: | ---: |
| M4 | 25 ms | 33.33 ms | 4,096 MiB |
| High | 40 ms | 50 ms | 4,096 MiB |

| Run | Route median ms | Route p95 ms | Drive p95 ms | Peak MiB | Route over 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| M4 day | 8.67 / 8.76 | 10.41 / 10.45 | 9.93 / 9.98 | 3906.19 / 3857.47 | 0 / 0 |
| M4 sunset | 10.57 / 10.62 | 12.54 / 13.28 | 13.03 / 13.52 | 3886.71 / 3972.14 | 0 / 0 |
| M4 night | 9.81 / 10.32 | 11.6 / 13.54 | 12.0 / 14.75 | 3874.19 / 3905.14 | 0 / 0 |
| M4 rain | 8.73 / 9.34 | 10.34 / 15.3 | 10.44 / 19.26 | 3950.22 / 3944.78 | 0 / 1 |
| High day | 13.77 / 14.15 | 15.41 / 16.59 | 15.03 / 16.77 | 3915.71 / 3916.21 | 0 / 0 |
| High sunset | 17.0 / 17.36 | 20.89 / 20.86 | 22.77 / 22.72 | 4034.72 / 3940.66 | 1 / 1 |
| High night | 15.42 / 16.24 | 18.29 / 19.2 | 19.77 / 19.38 | 3701.19 / 4095.38 | 0 / 1 |
| High rain | 15.17 / 15.55 | 21.53 / 22.25 | 21.4 / 22.41 | 4083.82 / 4028.63 | 1 / 3 |
| High rain loaded | 14.66 / 14.7 | 24.74 / 25.14 | 24.99 / 25.5 | 3980.74 / 3994.97 | 1 / 4 |

All 29,628 timed replay rows, including 216 checkpoints, matched the corresponding G58 records outside elapsed time and process peak. All 18 timing launches completed on the first attempt. High kept full effects on the 8 standard passes and switched to reduced effects five times on each loaded pass.

### Smoothness and regressions

The outdoor walk includes the gate, walk, handoff, corner, approach to the car and return. The route also includes indoor frames, transitions and shutdown. Threshold counts are cumulative. Blank intervals are excluded using the same warmup and checkpoint rules as G58.

| Series | Segment | Intervals | Over 16.67 ms | Over 33.33 ms | Over 50 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| Standard | Outdoor walk | 12,376 | 2,757 | 22 | 8 |
| Standard | Drive | 6,448 | 1,525 | 6 | 0 |
| Loaded High rain | Outdoor walk | 1,568 | 658 | 10 | 4 |
| Loaded High rain | Drive | 1,100 | 438 | 7 | 1 |

- **[G58 comparison](../g58/performance.csv).** High drive p95 at first sunset fell from 61.91 to 22.77 ms, repeat day from 54.09 to 16.77 and repeat night from 50.89 to 19.38. All 16 standard route p95s fell. The M4 rain repeat drive rose 0.42 ms to 19.26. Standard stalls fell from 227 to eight, loaded from 40 to five. Estimated mean background CPU also fell from 22.79% to 10.02% standard and 48.28% to 37.94% loaded. The timing change cannot be assigned solely to the renderer.
- **Stalls on foot.** Frame 270 at the gate took 57.07 and 59.08 ms on High sunset and 54.89 ms on repeat High night. In standard High rain the return stalled at frames 1708 and 1696 for 105.03 and 108.56 ms. The repeat also stalled at the handoff (421, 74.16 ms) and on approach to the car (924, 62.08 ms). M4 rain stalled at 970 for 58.01 ms on repeat.
- **Loaded High rain.** Apartment exit frame 267 took 28.77 / 31.62 ms versus 60.13 / 47.89 in G58. The handoff peaked at 18.70 / 24.49 ms. Run one stalled at frame 300 for 52.74 ms. Run two stalled at the corner (790, 54.77 ms), approaching the car (964 and 967, 151.18 and 57.52 ms) and driving (1223, 50.14 ms). At [G35’s two approach stalls](../banasree.md#g35-packaged-performance), frames 935 and 936, both passes stayed under 29 ms.
- **Driving pauses.** At [G55’s 867 ms spike](../g55/README.md) on frame 1391, the two loaded drives measured 12.78 / 14.53 ms. At [G57’s 225 ms spike](../g57/README.md) on 1443 they measured 16.23 / 12.95. At G58’s 273 ms spike on 1337 they measured 19.82 / 26.37. Frame 1524, which previously reached 402 ms in a separate diagnostic, stayed below 18 ms. The location of a pause varies between runs.
- **Memory.** Peaks rose against G58 in seven of 16 standard runs and both loaded runs. High night repeat reached its peak at drive frame 1182, up 131.19 MiB. High rain first reached 4,083.82 MiB on the return at 1694. The earlier [G56 daylight](../g56/README.md) overrun (4,097.83 MiB, return 1467) and [G57 rain](../g57/README.md) overrun (4,109.27 MiB, corner 695) happened at different stages. The G57 rain peak was already above 4,061 MiB by frame 302 versus 3,963 MiB in G60’s first High rain run. These are process high-water marks. They cannot identify individual allocations or rule out another overrun.

## What changed at the apartment exit

The archive contains the building shells, but several street fittings are built only when a player first sees them. In [G58’s first loaded traces](../g58/counters.csv), geometry reads alone took 14.98 and 16.32 ms as the view changed from one person to 115 at frame 267. The earlier queue had already gone quiet.

[World.cpp](../../Unreal/Source/DhakaLife/World.cpp) now prepares nearby entrance surfaces, service drops and meters, gate vents and the tea stall fittings while the player is inside. [Stage.cpp](../../Unreal/Source/DhakaLife/Stage.cpp) uses the existing home block scan and 1.5 ms upload window. One mesh can exceed that window. Shortcuts still use on-demand loading. The renderer keeps the same site IDs, materials, collision and drawing rules. No change to player inputs, traffic, navigation, simulation steps or save formats.

The [native check](../../Unreal/Tests/Banasree.cpp) emptied just the new cache entries in a test city, walked out in rain and compared vertex positions, normals, colours, texture coordinates and triangles. **Ten meshes matched** their ordinary first-use versions. A second preparation queued no duplicates.

### Separate engine diagnostics

[Aligned engine counters](counters.csv) · [Per-leg results](legs.csv) · [Historical counters](../g58/counters.csv)

“Before” uses the signed G58-identical control. “After” uses the G60 release. Each pair replays the same state. The four High monsoon traces ran under three continuous workers in before, after, after, before order. Keep them outside the 18 budget runs.

| Loaded trace | Background CPU | Exit ms | Geometry at exit ms | Gate frame 270 ms | Drive p95 ms | Stalls | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Before 1 | 40.18% | 28.93 | 8.66 | 31.38 | 24.96 | 5 | 4,017.00 |
| After 1 | 37.64% | 29.00 | 1.95 | 35.58 | 24.54 | 3 | 3,752.21 |
| After 2 | 38.24% | 35.37 | 1.87 | 48.19 | 25.05 | 0 | 3,706.44 |
| Before 2 | 37.37% | 36.53 | 11.70 | 55.40 | 25.09 | 1 | 4,027.33 |

The smaller geometry cost at 267 repeated. Total exit time barely moved. Drawing people took 7.16 / 7.47 ms after preparation versus 5.17 / 6.73 before. No road tile was built on that frame. Loaded route p95 actually rose from 24.75 to 24.86 and 24.37 to 25.21 ms in the two comparisons. Peak memory in these traces varied too much from the unprofiled runs to claim a saving.

At the release’s 151 ms approach spike (964), the two new traces measured 23.61 and 18.29 ms. The corresponding handoff (421) and driving (1223) frames stayed under 25 ms. A different pair of intervals in the first new trace took 81.63 and 76.80 ms near the corner. At the second of these, frame 782, the render thread took 142.62 ms and the game thread 21.13 ms. This is consistent with a rendering delay or wait. The game, render and GPU counters overlap and can span adjacent frames. They do not explain the unprofiled stalls.

**Gate follow-up.** Two additional High pairs ran without workers, control first at sunset and release first at night. Sunset exit time went from 19.65 to 13.74 ms and night from 17.15 to 12.87 ms. At frame 270 the sunset control took 54.93 ms with 5.86 ms on the game thread, 54.59 ms on the render thread and 58.06 ms on the GPU. The release took 39.98 ms. Neither built a tile or read geometry there. Night fell from 29.94 to 24.04 ms. This stall can occur on the unchanged build. It remains open on G60 given the three unprofiled misses at the same frame. Driving p95 increased in these traces, from 22.41 to 23.05 ms at sunset and 19.39 to 21.21 ms at night. Sunset switched to reduced effects once on the new build only.

All eight diagnostics matched 13,448 replay rows including 96 checkpoints. Engine records aligned at a two-frame offset with median error below 0.05 ms. The profiler stops before shutdown frame 1774, so the two stalls there lack counters. No diagnostic launch failed. The [interval log](intervals.csv) compares each trace with the corresponding unprofiled G58 timing or loaded run. Use the before and after traces themselves to compare profiling results.

**Decision.** Keep the earlier preparation. It reduced exit geometry work in every pair, preserved the replay and stayed inside the release budgets. No individual regional treatment was shown to cause a budget failure. Keep studies out of play and retain the gate, return, approach, memory and launch issues above for investigation.

## Road 5 on film

[Daylight](day.mp4) · [Sunset](sunset.mp4) · [Night](night.mp4) · [Monsoon](rain.mp4) · [HUD on foot](hud-rain.jpg) · [HUD driving](hud-day.jpg)

Each silent 24-second film places original G35 High on the left, G60 M4 in the centre and G60 High on the right. The [viewer](index.html) can enlarge any column. The six cuts centre on the flat door, gate, tea stop, junction, driver’s seat and drive. Recorded at 1440 × 900, streamed into 960 × 600 source movies and presented at 640 × 400 per column, 20 fps in scripted time. The HUD examples use the regular right shoulder.

**What to look for.** In daylight, follow the cables along the upper left edge during the drive. At sunset the grey-haired seller and the checked wrap on the customer stand out against the green tea screen. The cup remains visible in the rain, but umbrellas cover much of the upper junction view. The outdoor exchange is absent from the night cut. The player’s head and other pedestrians can still obscure the pavement.

**Alignment.** All 13,028 clean recording rows matched their G60 timing schedules after including the junction marker and scripted step duration. Across [both profiles](films.csv), G35 and G60 share the clock, weather, traffic and frame sequence. Camera position changed on 1,081 of 6,514 frames per profile, by up to 0.542 game units. The people count differed on one night step and one rain step per profile. Of [104 named checkpoints](checkpoints.csv), 96 matched throughout. Only position differed at the daylight, sunset and night junctions and night handoff, by at most 0.062 units. The films show the combined graphics changes since G35. Use the separate, same-state timing replays for performance.

**Recording failures.** On the first M4 night launch the game stopped before frame 1. The Mac crash report recorded SIGBUS on PSOPrecompilePool #0 in Metal compute pipeline creation. There was no video stream for FFmpeg. The retry hit the recorder’s 128 MiB free-space stop at frame 620, then the next launch was held at the outer space check. Both incomplete folders and logs are retained. After checking the control against G58, an APFS clone replaced its identical executable. Its hash and strict signature still matched. The third M4 night take and the High night take completed. Early recordings overlapped native or Python checks. No film readback entered the timing series.

## Automated play and city coverage

[Native results](native.txt) · [Fixed cameras](fixed.csv) · [Boundary gallery](../g58/index.html) · [District inventory](districts.csv)

- **Ordinary day.** Both runs took the lift, bought tea for Tk 20, exchanged contacts, drove to Hatirjheel and parked. The drive took 37 game minutes dry and 48 in heavy rain. After the invitation, the dry run paid Tk 95 for a ride and the wet run walked. Both met the guest at Hotel Neelima, paid Tk 230 for dinner, bought Tk 385 of groceries and slept at home. Reload at 06:00 restored Tk 862 dry and Tk 957 wet, the contact, outfit, shopping, car and plans. The Adabar alternate declined dinner.
- **Household and shared city.** Separate native fixtures exercised household savings, stock, seating, purchases, bills and clothing across reload. The shared tests covered separate controls and belongings, shared stock, midnight, movement, reunion and resident purchases. No live multiplayer or player database test. The Road 5 and Johnson Road round trips passed on both shoulders. Both ordinary drives prepared 93 road tiles, with zero on demand.
- **Clearance.** All 201 spawns, 450 entrances and 600 approaches to 300 guide storefronts passed. The 263,940 side displays cleared shutters. The tests found no new overlap or blockage. Traffic checks included 18,052 drivers, 1,187 signalised junctions, 124 rickshaw stands and 105 parking bays. The 50 skyline drives passed.
- **Boundaries.** The survey reproduced [4,447 ownership changes](../g58/README.md#what-the-crossings-cover) on 4,389 links. All [256 journeys](../g58/travel.csv) passed twice, including four drives through Agargaon, for 260 transitions per sweep. The 32 links sample 53 districts and all 22 adjoining regional pairs. These are game boundaries. Scripted drives clear moving traffic and buses for this test only. The sample cannot establish access on every road.
- **Views.** The 16 dry and rainy [fixed records](../g34/cameras.csv) matched on both profiles before and after the change. This compares clock, weather, traffic, position and direction. The tree in the second Banasree view, [Dhaka Uddyan foliage](../g58/index.html#16) and [Elephant Road awning](../g58/index.html#19) limit visibility. The [Satarkul pair](../g58/index.html#5) has no recorded daylight traffic. Keep the [earlier obstructed angles](../g58/README.md#packaged-review), Kamalapur station gate and Paltan approach as limitations.

### Unresolved returns

The complete [65-row diagnostic](../g58/returns.csv), [obstacle survey](../g58/obstacles.csv) and travel logs matched G58 byte for byte. The seven failures are straight out-and-back inputs on the left pavement at 0.32 game units beyond the kerb. They remain separate from the passing crossings.

| Link | Failed starts along link | Intersecting object | Passing offset |
| --- | --- | --- | --- |
| Sadarghat 107057 | 11, 14, 16, 18 m | Rickshaw 125105 | 0.44 |
| Uttara 114431 | 36, 43 m | Palm 263940 | 0.20 |
| Purbachal 87117 | 12 m | Rickshaw 307782 | 0.44 |

Omitting the corresponding site in memory also allows each return. All three sites remain in play. Two additional right-side lines on Purbachal links 87117 and 86881 start on asphalt. Neither those starts nor the offset controls establish how players would navigate the obstruction.

### District exceptions

The [150-row inventory](districts.csv) identifies every district, the regional report, whether the boundary sample visited it and any held-back pair. **28 districts use the regional treatment, 121 retain their previous streets with proposals confined to studies, and Kamalapur is an unchanged control.** Shared citywide work still applies. “Release” describes what is in play, without a player endorsement.

| Pass | Regional changes in play | Studies | Held back from tuning |
| --- | --- | ---: | --- |
| [Eastern homes](../g48/README.md) | Aftabnagar, Banasree, Merul Badda, Mugda, Sabujbagh | 8 | Khilgaon |
| [Historic core](../g49/README.md) | Bangshal, Nawabpur, Old Dhaka, Shankhari Bazar | 12 | Wari |
| [Northwest](../g50/README.md) | Kazipara, Mirpur, Mirpur 11 | 17 | Shewrapara |
| [Western compounds](../g51/README.md) | Dhanmondi, Mohammadpur | 10 | Adabar |
| [Campus and freight](../g52/README.md) | Karwan Bazar, New Market | 15 | Indira Road |
| [Offices and lake](../g53/README.md) | Banani, Gulshan, Gulshan 1, Hatirjheel | 13 | Niketan |
| [Centre and southeast](../g54/README.md) | Jatrabari, Motijheel | 12 | Paltan |
| [Northern approaches](../g55/README.md) | Tongi, Uttara | 16 | Azampur |
| [Working river](../g56/README.md) | Keraniganj, Sadarghat | 11 | Postogola |
| [Outer east](../g57/README.md) | Demra, Purbachal | 7 | Beraid |

## Visual reference and human outcomes

**Reference review.** [G59](../g59/comparison.md) compared 16 game pairs and seven pilot sets. Dated Google Street View scouting notes supplied visual orientation where available. The cartons and trolley at Karwan Bazar suggest wholesale use. The planted Dhanmondi wall and rougher Aftabnagar plot help separate different entrances and open spaces. Mirpur’s deck alone gives little evidence for a particular junction. The Sadarghat approach does not validate the jetty. The Hatirjheel lookup reached another street. **No matching scouting notes cover the ten held-back approaches.** Only the game supplied images and films here.

**Human outcomes.** Zero participant sessions. Recognition of streets or neighbours, unaided wayfinding, clothing familiarity and Bangla reading or language judgments are untested. The automated trips above measure movement and state. The [G46 pilot](../g46/review.html), [G47 controls](../g47/README.md) and [optional G59 materials](../g59/README.md) remain available.

## Build and test record

Started from G59 at `07c4f5c` with about 3.1 GiB free. Incremental Mac Development Game and Editor links used fresh paths, the existing Unreal 5.9 responses and APFS clones. The first stage stopped before signing at a 2.5 GiB space check. After accounting for the already linked 465 MiB executable, signing resumed with a 2 GiB check. That signed control matched final G58 exactly. A subsequent helper rewrote object paths before selecting inputs and skipped recompilation. Its output was excluded before capture. The corrected build verified the link inputs and rebuilt Stage, World and StreetLife for each target. The release used a 1.5 GiB staging check. Strict signing verification passed. Both runtime archives and both sets of five cooked files matched G58. Existing packages and saves stayed in place.

All 88 Python tests passed twice. The 20 native suites and three boundary programs ran before and after the renderer change with isolated saves. Only the latter set includes the new mesh test. The first browser check could not find Playwright. Setting its local module path resolved that. Chrome played all four 480-frame movies at 390 and 1400 px widths. All scene buttons, column choices and 18 run selections worked at each size. The [report generator](../../Unreal/compare-g60.py) also reproduced the 54 historical G58 timing rows for the corresponding metrics. Raw build outputs, logs, recordings and repeats stay under `Unreal/Saved/G60` on the review Mac. The signed stage is `release`.
