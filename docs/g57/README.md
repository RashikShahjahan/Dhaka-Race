# G57 · Outer east

[Compare 17 views](index.html) · [District counts](districts.csv) · [Repeat the checks](../../Unreal/README.md#g57-outer-east)

**Demra and Purbachal change in play.** Walk under the overlapping crowns beside the factory walls in Demra. On Purbachal’s Road 112, look past the shops towards the palms. The counter and first gallery stay in place while the roofline steps down. Seven other districts keep their previous appearance.

| Demra · Busy edge | Purbachal · Quieter stretch | Beraid · Held walk, study only |
| --- | --- | --- |
| [![Crowns on both sides of the street](High-day/02.jpg)](index.html#2) | [![Rickshaw on the wet straight](High-rain/05.jpg)](index.html#5) | [![Walking towards the corner](M4-study/15.jpg)](index.html#15) |

Views 1–8 compare the G56 appearance with the playable change. Views 9–17 compare the same baseline with proposals. Choose **Release** on the right to check the fallback. All are fixed cameras. Separate tests use the normal movement code.

## What the evidence supports

The two 2021 survey samples supplied historical leads. The Demra search area suggested a walled lane with palms. Neither sample establishes the present state of any individual plot. The sources below informed the choice of street uses and silhouettes. The designs reuse the game’s own painted trees, shop modules and roofs. No YouTube material, derived frames, copied photographs, traced geometry or extracted textures were used. Road data © OpenStreetMap contributors, ODbL 1.0. District names refer to the game map.

**[Demra](index.html#1) · Reviewed for play.** [Jugantor, 10 August 2025](https://www.jugantor.com/todays-paper/988476) describes a Ward 69 planting initiative including fruit trees. [Its 9 October report](https://www.jugantor.com/tp-city-news/1013567) places open ground and seasonal vegetation by the river. [January 2026 reporting](https://www.jugantor.com/tp-city-news/1048494) also describes busy, disrupted streets near Sarulia market. Keep the contrast local. Give existing trees fuller crowns near the lane and leave the industrial walls, shutters, traffic and walkers alone. The species mix and maturity are art choices. The planting announcement cannot establish how many saplings survived. The [busy edge](index.html#2) is visibly more crowded than the quiet historical lead. Verify the actual depth of shade and pedestrian density before extending it.

**[Purbachal](index.html#5) · Reviewed for play.** The evidence supports a developed road grid with substantial gaps between buildings.

- [Prothom Alo, 8 October 2025](https://en.prothomalo.com/bangladesh/em5rbfjyiw) reports 345 of 365 planned road kilometres in place. It lists 460 approved building designs, 90 completions and 77 buildings under construction. Road completion alone overstates the built skyline.
- [Amar Desh, 5 October 2026](https://www.dailyamardesh.com/amp/amar-desh-special/special-report/amdgc8kcu9x5r) describes idle plots in Sector 15 and sparse settlement elsewhere. [Dhaka Post, 22 November 2026](https://www.dhakapost.com/national/499928) puts completed or ongoing construction on about 300 of roughly 21,000 handed-over residential plots, around **1.4%**. [Somoy, 28 November](https://somoynews.com.bd/news/bangladesh/12cee1273534) gives a similar scale. The earlier and later accounts differ on handovers and count different things. This is an estimate of project-wide building activity, with no measured occupancy rate or matched parcel history for the 2021 view.
- Keep the occasional taller neighbour, existing construction frames and long [Road 116 sightline](index.html#8). The streets remain much more built up in the game than the reports suggest. Lowering selected rooflines lets more sky show without deleting an address or leaving an invisible obstacle. The ratios above never set an in-game building probability. Verify the actual infill along each road before changing footprints.

### Seven proposals awaiting evidence

The study applies the planting rule to existing trees only. Normal play keeps the prior streets in all seven districts. Each source gives a local lead. None establishes the spacing, species or height at the game turn.

| District | Local use and decision |
| --- | --- |
| [Sarulia](index.html#9) | [January 2026 utility works](https://www.jugantor.com/tp-city-news/1048494) affected the market approach. Check the recovered verge and space beside the wall separately on DND Canal Road. |
| [Tarabo](index.html#10) | [The Daily Sun, 4 June 2026](https://www.daily-sun.com/news/878105) documents a planting event at Bishwaroad. Check whether mature shade extends to a quieter shop junction. |
| [Shiddhirganj](index.html#11) | [BEPZA’s 2025–26 report, p. 56](https://bepza.gov.bd/public/storage/upload/annual_report/261126035421-5331Annual%20Report%202025-26.pdf#page=56) shows the Adamjee industrial approach. Check workshop lanes and spaces used for loading before transferring the entrance planting. |
| [Amulia](index.html#12) | [September 2026 reporting](https://www.ajkerpatrika.com/bangladesh/dhaka/ajpwemilb4cek) separates land handover from expressway construction. Check which planted edges survive along the ordinary streets. |
| [Dumni](index.html#13) | [BSS, 2026](https://www.bssnews.net/special-stories/445656) includes Dumni in its account of Dhaka’s canals. Check the difference between the canal bank and this shop lane during rain. |
| [Satarkul](index.html#14) | [The Business Standard, 2026](https://www.tbsnews.net/features/panorama/when-greater-badda-was-just-water-and-fields-1542916) places Satarkul in Greater Badda’s changing floodplain. Verify how much shade remains between shops and wires at the bend. |
| [Beraid](index.html#15) | [June 2025 regional study, p. 8](https://journals.juniv.edu/index.php/tjr/article/download/234/177#page=8) groups Beraid along the Balu. [The 2026 account](https://www.tbsnews.net/features/panorama/when-greater-badda-was-just-water-and-fields-1542916) gives wider settlement context. Check the corner on foot and how often branches overhang a trading frontage. |

## Placement and clearance

[OuterEast.h](../../Unreal/Source/DhakaLife/OuterEast.h) and [World.cpp](../../Unreal/Source/DhakaLife/World.cpp) limit each treatment to 800 map metres around a game start. A second check at each site keeps overlapping circles from assigning the wrong district. Both layers affect rendering only. No street, site, collision footprint, destination, camera clearance rule, control, simulation record or save field changed.

- **Demra** uses 235 broadleaf and 35 palm sites. A position seed selects mango or bakul crowns and the palms use the existing coconut model. Keep the Debdaru skirt used by the camera, trees rooted on asphalt and trees on divided or wider road surfaces unchanged. The seven studies use another 1,942 sites.
- **Purbachal** lowers 265 rooflines. Compute the scale from the original building first. Draw one upper row above the shop and move the roof, tank and other roof fittings down together. The rule preserves minarets, special roof courses, guide addresses and apartment gates. A deterministic sample also retains taller neighbours.
- [Native checks](../../Unreal/Tests/OuterEast.cpp) exercised all eight switch combinations, the store prompt at 307785, the original floor counts and tree species records, and the visible roof or tree at each test site. The two full runs produced identical district counts and travel logs.

### Walks and drives

[Travel records](travel.csv) match **4,234 paired positions** exactly with the layers off and on, or release versus proposal in Beraid. The test uses 50 ms ticks, day and rain, and both shoulders. Walk 24 m out, turn, then reverse the input for the same number of ticks. The Demra right pavement on 53204 from 14 m and the Purbachal left pavement on 87117 from 29 m returned within 0.81 m. Sedan drives on 53204 and 86881 from 5 m covered at least 85 m on asphalt. Driving tests remove moving traffic to isolate the route. Packaged views retain traffic.

**Beraid holdout.** [Shared code hashes](freeze.sha) were recorded before inspecting the route, looking up its references or choosing cameras. District membership was already in the study list. From 8 m on the right pavement of link 64203, walk to 32 m, turn towards the shops and look back. The first walk returned within 0.81 m. The [approach](index.html#15) shows the corner tree, the [turn](index.html#16) catches fruit overhead and a passer partly obscures the [return](index.html#17). The walk and visible study passed without adjusting the rules. Local recognition remains untested.

### Missed paths

[All return diagnostics](returns.csv) use the left camera shoulder in daylight. The side column records the pavement tested. Each off/on pair had the same path, including the failures. These are fixed lines, so a failed return alone cannot establish that a street is impassable.

| Street | First result and follow-up |
| --- | --- |
| Purbachal · 87117 and 86881 | At 12 m on Road 112 and 37 m on Road 116, the nominal right offset landed on asphalt at the first tick. Both returned within tolerance but failed the paving check. On Road 112 the left line from 12 m stayed paved but ended **12.49 m** away. Its swept strip intersects the existing rickshaw at 307782 from about 12.5 to 21.9 m. Starting beyond the stand at 29 m passed. Keep the earlier miss open. |
| Sadarghat · 107057 | All four G56 misses reproduced. From 11 m the walk left paving at step 347 and ended 12.76 m away. From 14, 16 and 18 m it ended 1.56, 1.47 and 1.38 m away. |
| Uttara · 114431 | Both G55 misses reproduced. From 36 and 43 m the walk ended 26.16 and 24.82 m away at 800 ticks. The 68 m control passed. |

## Build and visual checks

The volume began with 7.2 GiB free. Incremental Mac Development Game and Editor module builds reused the installed Unreal response files with new objects under `Unreal/Saved/G57`. The Game link and signing guards required 2.5 GiB and each packaged pass required 2 GiB. APFS clones of the G56 stage received a new executable and the generated entitlements. Strict signature verification passed. Both runtime archives and both copies of the five cooked files matched the baseline. [Build hashes](builds.json) include an unused intermediate link after a camera edit command failed. The final build recompiled the camera source for both targets.

The [first M4 study](first/) recorded all 14 images but failed the traffic check at Dumni with zero vehicles. The [second study](second/) includes the held route. Its Dumni view was inside a structure and the Tarabo wall hid nearly all of the change. [Preview camera records](previews.csv) retain both. The final cameras move those two viewpoints and adjust two Purbachal angles. All Beraid views and the frozen rules stayed fixed. Both full eight-set captures remain in separate local folders.

The final [gallery](index.html) contains 136 images. [Camera, time, weather and traffic](cameras.csv) matched within each lighting condition. High kept full effects and M4 used reduced effects. [Lossless M4 comparisons](pixels.csv) changed 6,491–50,021 pixels in views 1–8 when enabled. The release changed zero pixels in views 9–17. Enabling the study changed 19,478–57,156 pixels in those nine views. The extra study comparison in Demra view 2 differed by one pixel. Pixel counts do not establish recognition.

All 87 Python tests and 17 native suites passed. The checks included 201 spawns, 450 apartment entrances, 600 approaches to 300 guide shops, 124 rickshaw stands, 105 parking bays, 50 skyline drives, the G46 walks, traffic, dry and wet days, solo and household saves. The failed exploratory routes above are separate from the passing suites.

## Road 5 performance

**17 of 18 runs met all budgets.** High daylight passed twice. High rain exceeded the memory limit on its repeat. All medians, route p95s and driving p95s passed. Standard stalls fell from three to one. Loaded stalls rose from three to nine.

First / repeat on the 16 GiB M4, Mac Development, 1440 × 900, both shoulders, no screenshot readback. M4 allows a median of 25 ms and p95 of 33.33 ms. High allows 40 and 50 ms. Route and drive p95 are checked separately. Both profiles allow 4,096 MiB peak process memory. Loaded runs use three compression workers.

| Profile and light | Median ms | Route p95 ms | Drive p95 ms | Peak MiB | Over 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| M4 day | 8.82 / 10.89 | 10.78 / 15.86 | 10.21 / 15.35 | 3861.1 / 3936.9 | 0 / 0 |
| M4 sunset | 10.81 / 11.57 | 12.95 / 15.35 | 13.19 / 14.24 | 3958.3 / 3939.7 | 0 / 0 |
| M4 night | 10.62 / 11.0 | 13.06 / 15.33 | 13.29 / 14.2 | 3931.3 / 3927.1 | 0 / 0 |
| M4 rain | 10.53 / 10.48 | 14.62 / 14.54 | 14.22 / 14.45 | 3921.8 / 3931.6 | 0 / 0 |
| High day | 13.91 / 15.95 | 15.89 / 18.37 | 15.22 / 17.46 | 3912.7 / 3906.1 | 0 / 0 |
| High sunset | 17.93 / 18.72 | 21.56 / 22.09 | 23.37 / 24.25 | 3925.8 / 3932.7 | 0 / 0 |
| High night | 17.72 / 17.46 | 20.42 / 20.49 | 21.23 / 21.07 | 3910.2 / 3915.8 | 0 / 1 |
| High rain | 16.4 / 16.5 | 24.26 / 24.01 | 24.72 / 24.04 | 4049.0 / **4109.3** | 0 / 0 |
| High rain loaded | 16.66 / 16.44 | 28.07 / 26.27 | 28.8 / 26.76 | 4021.5 / 3745.7 | 1 / 8 |

[Matched replay](replay.csv) against G56 at `1742c38ea7b230e71a22e6407eeb43bfdc26d8d1` found no differences across 29,628 frame rows or 216 checkpoints, excluding only `ms` and `peak_bytes`. The [G35 comparison](g35-road5.csv) uses 7,254 matching walk and drive pairs out of 9,412 measured pairs on take one. The G46 pilot and G47 rebuilt G35 material are unchanged.

[Matched timing](performance.csv) shows **slower route p95 in both takes for seven of eight standard conditions**. M4 rain was mixed. The largest increase was M4 daylight take two, 13.13 to 15.86 ms. The largest driving increase was High rain take one, 22.28 to 24.72 ms. The only standard interval over 50 ms was the High night gate at frame 270 on take two, 51.36 ms. Road 5 exercises shared performance and simulation outside the two new scenes.

| Intervals across both takes | Measured | Above 16.67 ms | Above 33.33 ms | Above 50 ms |
| --- | ---: | ---: | ---: | ---: |
| Standard walk | 12,376 | 4,170 | 4 | 1 |
| Standard drive | 6,448 | 2,087 | 0 | 0 |
| Loaded walk | 1,568 | 950 | 32 | 0 |
| Loaded drive | 1,100 | 686 | 23 | 6 |

The walk subset includes the gate, handoff, corner, boarding and return. Apartment and counter intervals contribute to the route total. [All stalls](stalls.csv) include those legs.

**High memory.** [Peak by leg](memory.csv) shows G56’s first daylight miss of 4,097.83 MiB against G57’s 3,912.74 / 3,906.07. High rain peaked at 4,049.00 MiB on the first return. The repeat crossed 4,096 MiB at frame 551 and reached **4,109.27 MiB** at the corner, frame 695, before driving. G56 had passed both standard rain runs but reached [4,141.07 MiB in a separate diagnostic](../g56/memory.csv). The limit remains open.

**Loaded High rain.** [Apartment exit](exit.csv) frame 267 took 19.50 / 21.83 ms without load and **51.33 / 59.54 ms** under load, against G56’s 50.32 / 52.71 loaded. Driving p95 was 28.80 / 26.76 ms against 28.65 / 27.14. Both loaded runs switched to reduced effects four times, compared with three in each G56 run. Estimated background CPU was 38.65 / 38.67%, down from 42.89 / 40.45%.

The first loaded run stalled only at the exit. The repeat also stalled at the counter for 96.95 ms and during driving at 1334–1336, 1353 and 1443–1444. [Matched loaded frames](loaded-frames.csv) show **225.39 ms at frame 1443** against 21.71 ms in the first run and 17.76 ms in the G56 repeat. G55’s **867.27 ms pause at 1391** took 17.49 / 13.16 ms here. The older pause remains unexplained. A faster repeat at that point cannot close it.

## Outer east view timings

[Regional timings](regional.csv) cover 1,280 frames across 64 windows. Each cell shows p95 in ms with the art off → release, for frames 13–32 of a 36-frame hold without screenshot readback. Take two ran the release first. These views measure the affected streets. Continuous route budgets apply to the Road 5 replay above.

| View | M4 first | M4 repeat | High first | High repeat |
| --- | ---: | ---: | ---: | ---: |
| Demra lane | 9.3 → 9.4 | 9.37 → 9.23 | 12.32 → 12.21 | 12.56 → 12.05 |
| Demra shade | 9.19 → 9.19 | 9.16 → 9.26 | 13.27 → 12.65 | 13.04 → 12.55 |
| Demra bend | 9.44 → 9.25 | 8.7 → 9.3 | 14.84 → 13.12 | 14.01 → 13.21 |
| Demra return | 9.21 → 9.25 | 8.95 → 9.23 | 14.02 → 13.43 | 13.84 → 13.41 |
| Purbachal road | 8.98 → 9.11 | 9.07 → 9.17 | 12.78 → 11.66 | 12.53 → 11.6 |
| Purbachal setback | 9.09 → 8.96 | 9.12 → 8.97 | 12.77 → 11.85 | 12.6 → 11.89 |
| Purbachal opening | 8.92 → 9.11 | 9.03 → 8.91 | 13.21 → 11.6 | 12.19 → 12.29 |
| Purbachal horizon | 9.15 → 9.0 | 8.95 → 9.06 | 15.17 → 12.96 | 14.99 → 13.66 |

High stayed at full effects. Its p95 fell in 15 of 16 pairs. The exception was the second side opening, up 0.10 ms. M4 retained reduced effects. Its largest increase was 0.60 ms on the Demra bend. No road tiles were built in settled windows. The [engine’s PhysicalUsedMB samples](view-memory.csv) peaked at 3,827 / 3,565 off and 3,563 / 3,792 on in the High windows. The direction reversed between takes. These samples cover short holds and cannot substitute for process peaks across continuous play.

## Separate diagnostics

The following runs are outside the 18 budget runs. Baseline uses the signed G56 build. Off uses G57 with both switches disabled and on is the release. Day and rain use High. Sunset uses M4. For each plain comparison the order was baseline, off, on, then reversed on take two. Rain profiles ran between the two rain comparisons. The last loaded comparison kept three workers running continuously through baseline, off and on. Reductions count intervals of reduced effects on High.

| Test and take | Route p95 ms | Drive p95 ms | Maximum ms | Peak MiB | Over 50 ms | Background CPU % | Reductions |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| G57 loaded profile off rain 1 | 38.43 | 42.69 | 93.34 | 3887.0 | 25 | 45.16 | 3 |
| G57 loaded profile on rain 1 | 36.78 | 40.19 | 114.74 | 3725.3 | 18 | 46.31 | 3 |
| G57 profile off rain 1 | 24.41 | 24.79 | 66.31 | 3974.8 | 1 | 9.29 | 2 |
| G57 profile on rain 1 | 24.61 | 25.86 | 187.58 | 4032.7 | 2 | 16.97 | 3 |
| G56 loaded baseline rain 1 | 36.51 | 31.54 | 574.49 | 4009.2 | 42 | 47.19 | 4 |
| G57 loaded off rain 1 | 40.62 | 41.57 | 209.07 | 3814.7 | 41 | 55.1 | 3 |
| G57 loaded on rain 1 | 41.76 | 43.01 | 110.08 | 4001.4 | 54 | 55.39 | 3 |
| G56 baseline day 1 | 18.19 | 17.9 | 57.78 | 3905.5 | 1 | 9.63 | 0 |
| G56 baseline day 2 | 18.38 | 17.33 | 53.39 | 3698.7 | 1 | 11.35 | 0 |
| G56 baseline sunset 1 | 15.85 | 17.26 | 48.46 | 3939.1 | 0 | 17.18 | 0 |
| G56 baseline sunset 2 | 17.03 | 15.73 | 29.89 | 3862.5 | 0 | 11.89 | 0 |
| G56 baseline rain 1 | 24.2 | 25.01 | 94.36 | 4062.9 | 5 | 16.91 | 5 |
| G56 baseline rain 2 | 24.82 | 24.7 | 82.86 | 4065.4 | 4 | 17.32 | 5 |
| G57 off day 1 | 18.85 | 17.91 | 35.48 | 3905.7 | 0 | 11.1 | 0 |
| G57 off day 2 | 20.07 | 18.1 | 44.61 | 4023.1 | 0 | 15.37 | 0 |
| G57 on day 1 | 19.05 | 17.89 | 34.22 | 3898.0 | 0 | 10.74 | 0 |
| G57 on day 2 | 21.68 | 19.29 | 165.31 | 4007.0 | 5 | 17.05 | 2 |
| G57 off sunset 1 | 15.38 | 14.47 | 23.39 | 3907.7 | 0 | 9.87 | 0 |
| G57 off sunset 2 | 16.98 | 15.9 | 33.36 | 3948.5 | 0 | 12.29 | 0 |
| G57 on sunset 1 | 15.94 | 14.64 | 25.73 | 3926.1 | 0 | 9.76 | 0 |
| G57 on sunset 2 | 18.07 | 18.05 | 170.21 | 3952.8 | 5 | 16.49 | 0 |
| G57 off rain 1 | 24.32 | 24.49 | 58.01 | 3896.2 | 1 | 13.34 | 6 |
| G57 off rain 2 | 24.36 | 25.02 | 35.68 | 4050.8 | 0 | 10.19 | 4 |
| G57 on rain 1 | 24.56 | 25.07 | 36.66 | 3756.4 | 0 | 10.54 | 2 |
| G57 on rain 2 | 24.66 | 25.24 | 67.43 | 3972.3 | 2 | 20.08 | 6 |

**Day and sunset.** The six additional High daylight runs passed the memory check. The G57 release peaked at 3,897.97 / 4,007.02 MiB. The daylight release repeat had five stalls, including 165.31 ms while driving at frame 1214. All six M4 sunset drives met p95, but the release repeat stalled five times. Three occurred while driving at frames 1304, 1305 and 1307, peaking at 170.21 ms. The other five sunset diagnostics had none.

**High rain profiles.** [Engine counters](diagnostic.csv) aligned with a two-frame offset and median errors of 0.0305–0.0482 ms. There are [aligned samples](diagnostic-stalls.csv) for 44 of the 46 intervals above 50 ms. Both outside the trace occurred at frame 1774. With no workers, the release stalled for 187.58 ms while driving at 1513. The aligned render thread took 127.13 ms. A further 61.07 ms interval occurred on the return.

Under load, the profiled driving p95 was 42.69 ms off and 40.19 ms on. The [frame samples](rain-frames.csv) show the visible population rising from one to 115 at apartment frame 267. No road tiles were built on that frame. The game thread took 60.08 ms off and 80.62 ms on. Geometry reads took 19.24 / 19.33 ms and drawing people took 12.81 / 12.65 ms. Those two counters alone cannot account for the difference. The release also stalled for 114.74 ms at boarding frame 968. At drive frame 1443 the two loaded profile intervals were only 18.61 / 16.93 ms. They cannot explain the earlier 225 ms interval. Profile counters can overlap.

**Rain memory repeats.** High rain peaked at 4,062.92 / 4,065.44 MiB in the fresh G56 runs, 3,896.24 / 4,050.83 with G57 off and 3,756.41 / 3,972.30 with it on. The release repeat paused at the gate for 67.43 ms and during driving for 51.46 ms. These six runs passed the memory check. Variation between takes, starting memory and effects changes prevent isolating a cost for the new scenery. Keep both the standard G57 overrun and G56’s earlier diagnostic miss.

**Continuous load.** In order, G56, G57 off and G57 on recorded 42, 41 and 54 stalls. Six, eleven and nineteen occurred while driving. Drive p95 climbed from 31.54 to 41.57 to 43.01 ms. The exits took 61.76, 209.07 and 54.82 ms. G56 paused for 574.49 ms on the return at 1763. G57 on peaked at 110.08 ms at the corner. The profile comparison above showed fewer stalls with the layers enabled. Estimated background CPU in the continuous comparison rose from 47.19% to 55.10% and 55.39%. Test order and varying load leave the cause uncertain.

Across the 18 budget runs and 25 diagnostics, all 71,758 frame rows and 516 checkpoints matched the corresponding G56 standard or loaded replay. Older G1 checkpoint differences, including traffic counts, remain in the local logs. The fresh G56 baseline diagnostics are included in those totals.

## Open review

- Keep the [G46 pilot protocol](../g46/README.md#dhaka-player-review) and [G47 rebuilt G35 comparisons](../g47/README.md) intact for G59. No Dhaka player review took place. With names hidden, ask which street feels enclosed, where the view opens, and which turn leads back. Record recognition separately from navigation.
- Check Demra’s crowd density, the gaps between Purbachal buildings and the obscured Beraid return with local walkers. Keep the seven proposals outside play pending evidence.
- Retain the unsuccessful Sadarghat, Uttara and Purbachal lines for normal-control review. High memory, both loaded apartment exits, the driving spikes and G55’s long pause remain unresolved.
