# G58 · Travel across boundaries

[Look in both directions](index.html) · [Route list](routes.csv) · [Repeat the checks](../../Unreal/README.md#g58-travel-across-boundaries)

**All 256 trips reached the other side.** The 32 streets cover each of the 22 adjoining pairs of regional groups, plus one crossing inside each of the ten groups. No new blocked path or overlap appeared in the checks. Seven earlier fixed walking lines still fail. The G46 player review remains scheduled for G59.

| [Aftabnagar towards Banasree](index.html#1) | [Old Dhaka in rain](index.html#6) | [Purbachal towards Dumni](index.html#32) |
| --- | --- | --- |
| [![Looking past the wall to the cross street](day/01.jpg)](index.html#1) | [![Walking towards a bus under shop signs](rain/11.jpg)](index.html#6) | [![Foliage along the pavement](day/63.jpg)](index.html#32) |

## What the crossings cover

The district shown here is the closest game district spawn. These are game boundaries. The [survey](../../Unreal/Tests/BoundarySurvey.cpp) follows each road centre line to the next point equidistant from two district spawns and changes owner there. This found **4,447 changes on 4,389 links**, including 1,191 changes between regional groups. The [comparison](../../Unreal/compare-g58.py) reads the 150 assignments from the G48–G57 reports and requires coverage of every group pair in both travel modes.

The sample visits 53 districts. It favours roads with room on either side of the boundary, a continuous pavement and nearby buildings or trees. It includes quiet streets and districts where earlier proposals stayed out of play. The full city clearance survey below has wider coverage. The crossing sample cannot establish access on every link or represent every possible pair of districts.

- [Routes](../../Unreal/Source/DhakaLife/BoundaryRoutes.h) specify the link, distance from its start in map metres and signed offset from the kerb in game units. The [gallery](index.html) uses route numbers 1–32. The odd view number in the CSV looks forward and the next even number looks back.
- [Movement tests](../../Unreal/Tests/Boundaries.cpp) start independently at each end. They take 50 ms steps, in dry weather and heavy rain. Each direction gets a 26 m walk and a 37–70 m sedan drive. Walkers use the game tick, with opposite camera shoulders on the two legs. Drives use the normal sedan physics with moving road traffic and buses cleared as in G57. Packaged views, Road 5 and the ordinary day retain traffic.
- **[Nabisco to Kafrul](index.html#13)** exposed a test error. The [first sweep](first.csv) stopped four drives on link 127401 as soon as the player entered a third district. The pavement goes directly from Nabisco to Kafrul. The centre line passes through Agargaon from 41.49 to 65.26 m. The corrected test requires that sequence in both directions. The street itself stayed unchanged.
- Both complete [travel logs](travel.csv) matched byte for byte. There are 260 transitions in 256 trips because of the four additional Agargaon transitions. The largest distance from a planned endpoint was 0.77 m. No walking tick left paving and no sedan centre left asphalt. The car's own checks also cover wheel contact.

## What changes at the line

The [strip survey](strips.csv) looks 40 map metres each way from the walk midpoint, out to 25 m on either side of the centre line. It records tree positions along the street and building courses for models 1–7. The motion test compares the last draw list before each district change with the first after it. Counts below include repeated observations of the same objects.

| Check | Observation |
| --- | --- |
| Paving | Each path stayed on a single link. The road styles were Mixed on 25 links, Old on six and Gulshan on one. The [Old Dhaka walk](index.html#6) keeps the narrow frontage and continuous kerb. This test does not cross every kind of junction. |
| Tree spacing | The strips contain 97 tree centres. Across the 43 same-side intervals the median gap was 17.54 m. The widest, 72.63 m on [Ramna–Kakrail](index.html#21), spans the boundary. Gaps describe the planted layout. The 13,294 tree draws matched by position kept their tree type across the line. |
| Roofs | The strips contain 51 building centres. Of 15,716 paired roof draws, none switched roof style or deck height at the same horizontal position. The check folds together the two detail versions of each roof. It cannot judge roofs hidden behind nearer buildings. |
| People | The 15,903 paired non-player draws kept the same model, cloth, trim and cast age for the same actor key. The largest one-tick count change was 103 to 109 at [Mohammadpur–Shyamoli](index.html#12). All 103 remained present. People entering or leaving the draw list can still affect the impression of density. |

No abrupt substitution was detected for objects present on both ticks. Distance culling, occlusion, tree spacing and different uses on opposite sides of a street still produce visible differences. [Satarkul–Aftabnagar](index.html#5) had zero traffic records at both ends in daylight and one at each end in rain. The initial daytime camera check stopped on the zero count after saving all 64 images. The repeat matched all 64 camera and traffic records. The capture tool permits that result only for those two morning views. The traffic count includes vehicles outside the picture.

## Earlier return failures

[Return tests](../../Unreal/Tests/Returns.cpp) · [All lines and controls](returns.csv) · [Footprint intersections](obstacles.csv) · [G57 readings](../g57/returns.csv)

All 22 earlier diagnostic rows reproduced with the same step counts, turn, first step off paving and endpoint distance. That includes seven failed left-side starts with the outer east effects off and on, the passing Uttara control, and two right-side paving misses. The test holds forward for 24 m, turns 180 degrees, then holds forward for the same number of ticks. The original reading stops at 800 ticks. The starting offset is 0.32 game units beyond the kerb. Negative offsets in the table indicate the right side.

| Left pavement | Original line | What the follow-up isolated |
| --- | --- | --- |
| Sadarghat 107057 | From 11 m the walker left paving at tick 347 and finished 12.76 m away. From 14, 16 and 18 m the errors were 1.56, 1.47 and 1.38 m. | The line intersects rickshaw site 125105 at 10.5–19.9 m. All four starts passed at offset 0.44. Moving closer to the kerb to 0.20 failed all four. |
| Uttara 114431 | From 36 and 43 m the turns came at ticks 544 and 548. The cap left errors of 26.16 and 24.82 m. Extending the script to ticks 1088 and 1096 increased the errors to 81.52 and 81.80 m. | Palm site 263940 intersects the nominal line at 54.7–57.3 m. The 0.20 line clears the palm and passes from both starts. The 0.44 tests also returned within tolerance but that strip intersects other fixtures. The 68 m control passed. More time alone cannot fix the turn. |
| Purbachal 87117 | The left walk from 12 m ended 12.49 m away. The 29 m control passed. | The strip intersects rickshaw site 307782 at 12.5–21.9 m. The 0.44 line returned within 0.81 m. At 0.20 it also meets a pole footprint and misses by 40.70 m. The nominal right walks here and on 86881 still start on asphalt. |

For each suspect site the test starts a separate in-memory city and omits just that site from the block index. **All seven original starts then returned within 0.81 m on paving**. This diagnostic affects both drawing and collision. No site was removed from the game, archive or saves. The [footprint check](../../Unreal/Tests/BoundarySurvey.cpp) samples the intended straight line every 0.1 m with the player's 0.071-unit radius. The actual player can slide around an obstacle, so an intersection alone does not imply an impassable pavement. The passing offset controls show viable alternatives. Keep the original lines open for normal-control review.

## Ordinary day and citywide checks

[Native results through the skyline drives](native.txt)

The [ordinary day](../../ROADMAP.md#first-playable-milestone) ran through [normal movement and interactions](../../Unreal/Tests/Day.cpp). Both runs showered, changed clothes, ate, took the lift, paid Tk 20 for tea, exchanged numbers, drove to Hatirjheel, parked and walked by the lake. They received the invitation, arranged dinner, met at Hotel Neelima in Rampura, paid Tk 230 for two, bought Tk 385 in groceries and returned to the Banasree apartment. The alternate start in Adabar declined dinner and retained the contact.

| Solo trip | Drive to the lake | Onward travel | Dinner time / guest arrival | Reload after bills |
| --- | --- | --- | --- | --- |
| Dry | 37 game minutes | Tk 95 ride | 18:55 / 18:35 | 06:00 · Tk 862 |
| Heavy rain | 48 game minutes | Walked | 18:20 / 18:00 | 06:00 · Tk 957 |

After sleep, a fresh game restored the entrance, outfit, two pantry items, empty bag, funds, contact, dinner receipt, upcoming plan and parked car. The independent [household tests](../../Unreal/Tests/Native.cpp) restored savings, purchases, clothes, restaurant seating, stock, bills and account history. Tests used separate files inside the new G58 work directory. The invalid-save test only touches its own fixture.

All 87 Python tests passed. The capture suite then passed all 43 tests including the new check for the quiet street. The 20 existing native suites and three G58 programs completed. The return diagnostics above report individual failures separately.

- All **201 spawns, 450 apartment entrances and 600 approaches to 300 guide storefronts** passed. All 263,940 side displays cleared shutters, and 17,394 paired displays used different finishes. The same counts appear in G57. No new overlap or blockage was detected in these checks.
- Traffic checks covered 18,052 drivers at the spawns, 1,187 signalised junctions, 124 rickshaw stands and 105 parking bays. The 50 skyline drives and the dry and rainy walks and drives in the four fixed-camera districts passed. The Road 5 gate and Johnson Road return tests also passed.
- Shared city, walking and street suites exercised join and leave, separate controls and belongings, shared stock, midnight, collision, movement replay, outfit and wave updates, splitting across districts and reuniting. These were native M1, M4 and M5 checks. No live multiplayer service or player database was used.

## Packaged review

[Build hashes](builds.json) · [First camera positions](previous-views.csv) · [Corrected cameras](cameras.csv) · [Fixed records](fixed.csv)

The volume started with 4.6 GiB free. Incremental Mac Development Game and Editor builds used new output paths, existing response files and unchanged G57 objects. An early helper named select.py shadowed the Python standard library and stopped the first build script before compilation. Renaming it allowed the build. Both APFS stage clones passed strict signature verification. Both copies of the runtime archive and all five cooked files matched G57. The guards reserved 2.5 GiB before linking the Game and signing and 2 GiB before runs. The 36 native game objects were byte-identical to G57.

The first cameras aimed at the endpoints. The actual lens sat about 17.5 map metres behind them, sometimes inside a wall. See [30](initial/30.jpg), [31](initial/31.jpg), [50](initial/50.jpg) and [60](initial/60.jpg). Only the G58 inspection camera changed in the second build. It puts the eye at the tested point and the aim farther along the street. Each final pair is 26 m apart with opposite horizontal directions. The [Dhaka Uddyan tree](index.html#16) still partly hides the street. The [Elephant Road reverse view](index.html#19) is under an awning. See the earlier [approach](initial/37.jpg) and [reverse angle](initial/38.jpg) for context. Neither obstruction stopped movement.

The first signed build supplied the [Road 5 M4](road-M4.jpg) and [High](road-High.jpg) sheets and the first fixed checks. The final signed build supplied the crossing gallery and the 18 standard and loaded timings. Each package used isolated user directories. The early daylight repeat matched camera records but some PNG files differed in bytes. High switched effects during capture. Do not interpret the images as pixel-identical.

Both final crossing sets matched on all 128 camera, weather and traffic records. High reduced effects once in daylight on each pass, and once then twice in rain. The High fixed-camera repeat matched all 16 initial records. Both fixed sets switched once in daylight and stayed at full effects in rain. The first M4 daylight timing started while the last gallery thumbnails were being exported. The timing table retains that launch.

| Fixed camera pair | Day | Rain |
| --- | --- | --- |
| Banasree | [1](fixed/day-01.jpg) · [2](fixed/day-02.jpg) | [1](fixed/rain-01.jpg) · [2](fixed/rain-02.jpg) |
| Old Dhaka | [3](fixed/day-03.jpg) · [4](fixed/day-04.jpg) | [3](fixed/rain-03.jpg) · [4](fixed/rain-04.jpg) |
| Gulshan | [5](fixed/day-05.jpg) · [6](fixed/day-06.jpg) | [5](fixed/rain-05.jpg) · [6](fixed/rain-06.jpg) |
| Hatirjheel | [7](fixed/day-07.jpg) · [8](fixed/day-08.jpg) | [7](fixed/rain-07.jpg) · [8](fixed/rain-08.jpg) |

All 16 [G34 records](../g34/cameras.csv) matched on M4 and High, including the district, frame, clock, weather, traffic, position and direction. The Banasree tree still cuts across the second view, and the Hatirjheel rail and water remain visible through the rain.

[Road 5 checkpoints](checkpoints.csv) align by named event with all 156 rows in the [historical table](../g35/checkpoints.csv). Each of the eight screenshot runs records 12 images and the replay log. The G35 schedule locates the additional junction tick in the log. Of 104 G35 comparisons, 96 matched every compared field. Only position differed at the day, sunset and night junctions and night handoff on both profiles, by at most 0.062 game units. The same positions appear in G57. The older G19 High comparison matched 18 of 52 rows. Its other differences include timing, camera and traffic. The eight screenshot runs matched all 13,028 G57 frame rows except elapsed time and peak memory. Keep their readback stalls separate from the timing runs.

## Road 5 performance

**15 of 18 runs met every budget.** High driving p95 missed in the first sunset run and the daylight and night repeats. Every median, full-route p95 and memory measurement passed. [Replay equality](replay.csv) against G57 at `a367cdb4c8008ca59b605a1040a96c684347bf1e` covered 29,628 rows including 216 checkpoints across those 18 runs. Only `ms` and `peak_bytes` were excluded.

First / repeat on the 16 GiB Apple M4 at 1440 × 900, Mac Development, both shoulders, no screenshot readback. M4 uses 75% resolution with reduced effects and High starts at 100% with full effects. Median limits are 25 and 40 ms. Route and drive p95 limits are 33.33 and 50 ms respectively. Both profiles allow 4,096 MiB. Loaded runs keep three compression workers active between takes.

| Profile and light | Median ms | Route p95 ms | Drive p95 ms | Peak MiB | Above 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| M4 day | 11.30 / 12.83 | 15.37 / 20.30 | 15.35 / 21.35 | 3928 / 3946 | 0 / 3 |
| M4 sunset | 12.21 / 14.33 | 16.31 / 20.34 | 15.58 / 21.89 | 3962 / 3856 | 0 / 6 |
| M4 night | 12.47 / 13.21 | 19.11 / 24.11 | 17.06 / 32.93 | 3930 / 3906 | 4 / 6 |
| M4 rain | 13.23 / 12.04 | 20.94 / 18.57 | 20.70 / 18.84 | 3928 / 3896 | 11 / 2 |
| High day | 15.84 / 17.31 | 30.39 / 36.48 | 31.91 / **54.09** | 4010 / 3953 | 19 / 37 |
| High sunset | 18.79 / 19.03 | 30.20 / 35.44 | **61.91** / 49.68 | 4054 / 3914 | 25 / 28 |
| High night | 18.06 / 17.81 | 24.35 / 28.31 | 33.40 / **50.89** | 3998 / 3964 | 16 / 21 |
| High rain | 16.71 / 15.99 | 33.59 / 27.37 | 44.23 / 31.85 | 4026 / 3964 | 29 / 20 |
| High rain loaded | 15.93 / 15.16 | 31.09 / 33.13 | 28.00 / 36.61 | 3978 / 3976 | 15 / 25 |

[Matched timing](performance.csv) shows slower route and driving p95 on **all 16 standard runs**. The largest drive increase was 38.54 ms on High sunset take one. Estimated background CPU was higher in all 16 pairs, reaching 34.24% on the High daylight repeat against 9.50% in G57. The differences warrant investigation even though the game state matched.

| Measured intervals across both takes | Total | Above 16.67 ms | Above 33.33 ms | Above 50 ms |
| --- | ---: | ---: | ---: | ---: |
| Standard walk | 12,376 | 5,564 | 288 | 98 |
| Standard drive | 6,448 | 2,741 | 321 | 127 |
| Loaded walk | 1,568 | 788 | 87 | 29 |
| Loaded drive | 1,100 | 514 | 45 | 8 |

[All stalls](stalls.csv) rose from one to 227 on the standard route and from nine to 40 under load. The table separates the outdoor walk and the drive. Route totals also include indoor and shutdown intervals. The longest standard pause was **330.14 ms** during the High sunset repeat at frame 1049. Separately, the eight visual runs had 93 stalls, including a 359.33 ms High sunset return.

**[Memory](memory.csv).** G56 High daylight peaked at 4,097.83 MiB. Here daylight reached 4,009.55 / 3,952.72 MiB. G57 High rain reached 4,109.27 MiB on its repeat. Here it reached 4,026.08 at the corner and 3,963.55 at the handoff. The highest budget run was High sunset at 4,054.05 MiB, just 41.95 MiB below the limit. The older intermittent overruns remain open.

**[Rain at matched frames](rain.csv).** At apartment exit frame 267 the visible population jumped from one to 115. Unloaded intervals were 33.55 / 20.57 ms. Loaded intervals were **60.13 / 47.89 ms** against G57's 51.33 / 59.54. The two loaded drives had p95 of 28.00 / 36.61 ms against 28.80 / 26.76. Background CPU was 47.67 / 48.89% against 38.65 / 38.67%. Both G58 takes reduced effects three times.

- At G55's 867.27 ms pause, frame 1391, the loaded drives took 13.89 / 23.06 ms.
- At G57's 225.39 ms pause, frame 1443, they took 12.60 / 20.77 ms.
- The loaded repeat instead took **273.08 ms at frame 1337**, against 14.30 on take one and 14.76 in G57's repeat. The first G58 take also paused for 208.37 ms at the handoff. Faster readings at the two historic frames do not explain the pauses.

## Separate High diagnostics

These [12 runs](diagnostics.csv) are outside the 18 budget runs. All 20,172 frame rows including 144 checkpoints matched the corresponding G57 replay on the same state fields. The [full stall list](diagnostic-stalls.csv) includes shutdown. The fresh pairs ran on the same machine, sequentially. G57 ran first except in daylight.

| Light | Drive p95 ms, G57 → G58 | Stalls, G57 → G58 | Background CPU %, G57 → G58 | Peak MiB, G57 → G58 |
| --- | ---: | ---: | ---: | ---: |
| Sunset | 31.86 → 23.59 | 33 → 4 | 34.29 → 21.92 | 4050 → 4046 |
| Day | 19.72 → 31.16 | 2 → 29 | 17.75 → 34.60 | 3749 → 4035 |
| Night | 37.14 → 21.77 | 44 → 3 | 42.09 → 15.42 | 3989 → 3880 |
| Rain | 30.87 → 37.79 | 13 → 34 | 30.91 → 31.01 | 4043 → 4030 |
| Rain with three workers and profiling | 38.04 → **54.12** | 25 → 97 | 50.85 → 62.38 | 3723 → 3967 |

All eight fresh unprofiled runs passed the budgets. The G58 rain drive still paused for **402.06 ms at frame 1524**, with nearly the same estimated background CPU as G57. Daylight was also slower in G58. Sunset and night were faster. The fresh G57 stalls and variable load make it hard to assign a build cost. Keep the deterioration against the recorded G57 baseline open.

[Engine samples](counters.csv) include two loaded profiles of the first signed G58 build, followed separately by the fresh G57 and final G58 pair with three workers kept running across both launches. All four traces aligned at a two-frame offset, with median error under 0.054 ms. The trace stops before frame 1774. The stall at that frame in each run has no matching counters.

- **Initial G58 profiles.** Driving p95 was 33.32 / 41.31 ms with 6 / 28 route stalls. At frame 267 the exit took 45.85 / 63.84 ms. The game thread took 44.78 / 64.10 ms, geometry reads 14.98 / 16.32 ms and drawing people 7.79 / 11.13 ms. Both took about 14 ms at 1337.
- **Fresh loaded pair.** G57's route p95 was 36.68 ms. Final G58 reached **52.32 ms** and exceeded both p95 limits. The exit took 67.37 → 39.02 ms. No road tiles were built at the exit. The longest final G58 interval was 234.21 ms inside the apartment at 239.
- **Driving.** At 1337 the fresh pair took 22.10 → **135.08 ms**. During that G58 interval the game thread measured 12.36 ms, the render thread 209.46 ms and the GPU 129.69 ms. No tile was built. This points to the rendering work or waits around it for further investigation. Counters overlap and can span adjacent frames. The earlier 273 ms interval was unprofiled. At 1391 and 1443 the final trace recorded 18.11 and 14.75 ms.

## Open review

- Keep the three driving p95 misses, the loaded profile misses, the memory history, exit stalls and driving spikes open. The same replay state can produce quite different frame times.
- Retain the seven failed returns, right-side asphalt starts, quiet Satarkul link and partly hidden views for normal-control review. Leave regional studies outside play.
- No Dhaka player review took place. Preserve the [G46 pilot](../g46/review.html), [review protocol](../g46/README.md#dhaka-player-review) and [G47 rebuilt G35 comparisons](../g47/README.md) for G59. These labelled views cannot establish recognition or wayfinding.
