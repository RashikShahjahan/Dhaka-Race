# Road 5 · From the kerb to the gate

[Roadmap](../../ROADMAP.md#graphics-roadmap) · [Repeat the checks](../../Unreal/README.md#g38-road-edges) · [Cameras](cameras.csv) · [Package hashes](builds.json)

At the tiled gate, the ramp lines up with the home prompt. The gate itself sits a little to the left. Two worn tracks cross the row of drain lids and angle towards a pair of shallow steps. Turn west to see the brick path under the tall blue screen. To the east, a patched strip with earth along its edges leads to the pots. Look across the road for the wider brick apron at Shital Tea House.

[![Looking along the ramp to the tiled gate in rain](high-rain-02.jpg)](high-rain-02.jpg)

## Four entrances

The original columns use the same package with the G38 meshes switched off. The [G36 lot ledger](../g36/lots.csv) records the gates and the retained tea shop. The distances below follow Road 5 east from the junction.

| Frontage | Original · 08:00 | G38 · 08:00 | G38 · 16:10 monsoon |
| --- | --- | --- | --- |
| Screened stair · 30.37 m | [![Plain pavement](high-originalday-05.jpg)](high-originalday-05.jpg) | [![Staggered brickwork](high-day-05.jpg)](high-day-05.jpg) | [![Lids at the foot of the stair](high-rain-05.jpg)](high-rain-05.jpg) |
| Tiled gate · 52.86 m | [![Gap between the drains](high-originalday-01.jpg)](high-originalday-01.jpg) | [![Tapered apron](high-day-01.jpg)](high-day-01.jpg) | [![Ramp in rain](high-rain-01.jpg)](high-rain-01.jpg) |
| Planted grille · 78.38 m | [![Pots and original paving](high-originalday-06.jpg)](high-originalday-06.jpg) | [![Repaired path](high-day-06.jpg)](high-day-06.jpg) | [![Soft edges near the pots](high-rain-06.jpg)](high-rain-06.jpg) |
| Shital · 79.60 m | [![Counter facing the street](high-originalday-07.jpg)](high-originalday-07.jpg) | [![Brick apron at the tea counter](high-day-07.jpg)](high-day-07.jpg) | [![Wet approach to Shital](high-rain-07.jpg)](high-rain-07.jpg) |

Look closer at the step [before](high-originalday-03.jpg) and [after](high-day-03.jpg), then the drain [before](high-originalday-04.jpg) and [after](high-day-04.jpg). The narrow marks in the lids are painted lifting sockets. Underneath them the cover is continuous. The slotted iron grille beside the new covers and the grooved ramp are original.

| Second angle | Original · High | G38 · High | G38 · M4 |
| --- | --- | --- | --- |
| Gate from the east | [Original](high-originalday-02.jpg) | [Daylight](high-day-02.jpg) | [Rain](m4-rain-02.jpg) |
| Gate from the west, rain | [Original](high-originalrain-01.jpg) | [Gate](high-rain-01.jpg) | [Gate](m4-rain-01.jpg) |
| Planted shoulder, rain | [Original](high-originalrain-06.jpg) | [Soft edge](high-rain-06.jpg) | [Soft edge](m4-rain-06.jpg) |
| Tea apron, rain | [Original](high-originalrain-07.jpg) | [Tea](high-rain-07.jpg) | [Tea](m4-rain-07.jpg) |

## On foot in rain

| Approach | High | M4 |
| --- | --- | --- |
| Walk east | [![Towards the pots](high-rain-09.jpg)](high-rain-09.jpg) | [![East on M4](m4-rain-09.jpg)](m4-rain-09.jpg) |
| Walk west | [![Towards the screen](high-rain-10.jpg)](high-rain-10.jpg) | [![West on M4](m4-rain-10.jpg)](m4-rain-10.jpg) |
| Cross to Shital | [Look for the brick apron](high-rain-11.jpg) | [Tea counter](m4-rain-11.jpg) |
| Cross home | [Look for the ramp](high-rain-12.jpg) | [Home gate](m4-rain-12.jpg) |

| Shoe contact | Original · High | G38 · High | G38 · M4 |
| --- | --- | --- | --- |
| Ramp | [![Original slope](high-originalrain-13.jpg)](high-originalrain-13.jpg) | [![Standing on the slope](high-rain-13.jpg)](high-rain-13.jpg) | [![Same slope on M4](m4-rain-13.jpg)](m4-rain-13.jpg) |
| Covers | [![Original paving](high-originalrain-14.jpg)](high-originalrain-14.jpg) | [![Shoes at a drain joint](high-rain-14.jpg)](high-rain-14.jpg) | [![Drain joint on M4](m4-rain-14.jpg)](m4-rain-14.jpg) |
| Bricks | [![Original stair approach](high-originalrain-15.jpg)](high-originalrain-15.jpg) | [![Shoes on brick](high-rain-15.jpg)](high-rain-15.jpg) | [![Brickwork on M4](m4-rain-15.jpg)](m4-rain-15.jpg) |

The [daylight ramp](high-day-13.jpg), [lid joint](high-day-14.jpg) and [brickwork](high-day-15.jpg) use the same three standing positions. Compare the M4 daylight views of the [gate](m4-day-01.jpg), [screen](m4-day-05.jpg), [pots](m4-day-06.jpg) and [tea shop](m4-day-07.jpg).

The sampled views show continuous covers, supported steps and visible soles. In the [reverse tea view](high-rain-08.jpg) a passing customer hides part of the apron. Umbrellas cut into both crossing views.

**Player review is open.** Walk both ways in the rain with normal controls. Look back for the gate from the car and cross towards the tea counter. Record any patch that reads as a hole, a missed prompt, a hovering tread or a shoe disappearing into the ground. The close views above sample standing poses. They cannot settle foot contact through every stride.

## Verification

- The pilot changes four Banasree frontages. [RoadEdges.h](../../Unreal/Source/DhakaLife/RoadEdges.h) fits the approach to each opening. At the planted gate and tea counter the ground drops behind the pavement. The paint continues on the lower surface. Only the gate recess contains raised treads.
- The [Road 5 tests](../../Unreal/Tests/Banasree.cpp) sampled the three vertices and centre of every new triangle. Exposed paint stays below the street actor offset of 0.004 world units. The higher geometry stays inside the solid lot. The tests also measured the existing wedge at ten points.
- A native comparison against G37 at `2261357` covered 12,375 road tiles, 4,414,504 triangles and 612,279 static footprints. Both builds gave SHA-256 `b591014ff3463ec83c79f93b906da4bf59cdfa0e3869925a38e65ea003a79251` for the same stream of road vertices and indices in block order, followed by footprint centres, axes, half extents and ramp records in site order.
- Two native monsoon runs crossed the street both ways, walked to the sedan, boarded, drove towards the gate, stopped, parked and entered home. The westbound driver walked around the parked car to cross back. Separate approaches reached Shital and entered through the ordinary prompt from either side. A test bus held on the Road 5 link in each direction completed both boarding animations with the clock paused. This fixture adds no scheduled stop.
- All 81 Python tests passed. Native checks covered 201 spawns, 450 apartment entrances and 600 approaches to 300 guide shops. The ordinary day passed dry and wet through the next morning’s save and reload.
- The Mac Development executable was rebuilt and both local apps signed. The city archive and all five cooked files kept their G37 hashes. The two profiles produced 120 isolated screenshots at 1440 × 900. For each time of day the logged camera, minute, rain and traffic counts matched across profiles and with the artwork disabled.

## Packaged Road 5 replay

All eight standard runs and both loaded runs met the [profile budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass) on a 16 GB Apple M4 at 1440 × 900. All 13,028 standard steps matched the [G37 recording](../g37/performance.csv) on every logged field except frame time and peak memory. Both loaded runs matched the same High rain route.

The table compares whole-route p95 frame times in milliseconds. The [full measurements](performance.csv) separate outdoor walking from driving. M4 rendered at 75% and High at 100%.

| Profile | Day | Sunset | Night | Monsoon | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| M4 · G37 | 13.36 | 15.71 | 12.13 | 13.64 | 3,917 |
| M4 · G38 | 16.12 | 15.14 | 13.55 | 14.77 | 3,955 |
| High · G37 | 16.22 | 20.84 | 21.43 | 23.81 | 4,043 |
| High · G38 | 16.27 | 22.22 | 21.08 | 24.06 | 3,985 |

**Stalls remain.** G38 recorded [19 frames above 50 ms](stalls.csv) across the standard runs, compared with [20 in G37](../g37/stalls.csv). Six of the eight High sunset stalls were at the gate. High monsoon took 249 ms on the walk to the car at frame 922 and 225 ms while driving at frame 1417. The timing differences include changes in background load. These runs cannot isolate the cost of the new meshes.

### High monsoon with three CPU workers

| Run | Walk / drive p95 (ms) | Route p95 (ms) | Frames above 50 ms | Peak MiB | Background CPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| First | 29.61 / 29.30 | 28.12 | 2 | 3,910 | 45% |
| Second | 28.71 / 26.75 | 26.63 | 1 | 3,883 | 41% |

Frames 922 and 1417 stayed under 19 ms in both repeats. Both had a stall at the gate, at frame 271 and 269 respectively. G37 also stalled near frame 270 in both loaded runs. High switched to reduced effects three times during each loaded G38 run.
