# G43 · Vehicles and stops

[Try the six street views](index.html) · [Reproduce the checks](../../Unreal/README.md#g43-vehicles-and-stops) · [Compare G42](../g42/README.md)

[![A rickshaw at the Gulshan kerb in rain](high-rain-18.jpg)](index.html)

## Reading the street

In A–F, decide which vehicles you could use. Record the clue you relied on before revealing the key. Repeat in rain and at M4 resolution. Then find the walking strip through each waiting group. Try the two bus directions without enlarging the lettering first.

| View | What the game offers | What to look for |
| --- | --- | --- |
| [A · Banasree](high-day-19.jpg) | Parked cars | The pale car closely resembles D. Neither parked car has a roof tab. |
| [B · Gulshan](high-day-18.jpg) | Hire the rickshaw | Two cream bars on a green panel with a gold rim above the handlebar. It turns almost edge-on [from the side](m4-day-22.jpg). |
| [C · Hatirjheel](high-day-17.jpg) and [F · Old Dhaka](high-day-15.jpg) | Parked bicycles | Both have baskets and kickstands. One has an empty carrier, the other a strapped carton. A [third cycle](high-day-23.jpg) carries folded cloth. |
| [D · Road 5](high-day-20.jpg) | Use the household car | The same two bars sit on the roof while the player is on foot. A [passing umbrella](m4-rain-20.jpg) can cover the lower body. |
| [E · Terminal](high-day-21.jpg) | Board a stopped bus with room | The mark sits over the steps on both sides. It disappears when full or moving. [Rain](high-rain-21.jpg) hides the steps behind umbrellas. Compare the [clear side study](high-rain-24.jpg). |

The mark is a visual cue for the existing interactions. Proximity, fares and other conditions still apply. The destination uses the same terminal lookup as the boarding menu. Compare [AFTABNAGAR](high-day-25.jpg) with [BANASREE](m4-rain-10.jpg). The original Bangla remains below the new stencil and on the sides. Through traffic keeps its livery without suggesting that the player can board.

### Vehicle studies

- Compare the [jade](high-day-01.jpg), [plum](high-day-02.jpg) and [blue](high-day-03.jpg) hoods. The two outer folds have alternating panels and sawtooth edging. The existing lotus and river paintings, inner lining, seat and handrail remain exposed.
- Compare [uprights](high-day-04.jpg), [rails](high-day-05.jpg) and [diagonals](high-day-06.jpg) on the CNGs. On the six bus liveries, short strokes and mismatched [paint repairs](high-day-11.jpg) sit on the solid skirt away from the sliding doors and wheel arches.
- [Two cartons](high-day-07.jpg) and a [canvas load](m4-rain-08.jpg) share a rack fitted to each van roof. School pickups stay clear. Route and site seeds keep the fittings stable. The game still uses the original fleet mix, collision bounds, wheels and passenger mounts.

The [camera log](cameras.csv) covers the same 25 views in daylight and monsoon on both profiles. Positions, clock, weather and traffic matched across profiles. Views 1–11 and 24–25 are close studies with nearby traffic and pedestrians cleared and the subject posed for inspection. The outbound and return examples set the direction and availability explicitly. Views 12–23 use the normal street population at a fixed clock. The review images are JPEG exports of the 100 packaged frames.

The first 21-view study cut off wheel edges and placed walls in front of three bus views. Moving the cameras exposed the route boards. A second study still placed the camera and much of a rickshaw behind walls at the existing Gulshan site near map coordinates (1630, 238.875). The final views use an open approach to another Gulshan stand. The earlier site's layout and access need separate review. No stand or wall moved. A passer still obscures the [Road 5 rear wheel](high-day-16.jpg) in daylight. The second angle keeps that first result in context.

## Waiting beside the line

The solo public line uses its existing stop nodes. [Road 5](high-day-12.jpg), [the avenue](high-day-13.jpg) and [Aftabnagar](high-rain-14.jpg) have room for a pair. The other two stops remain open. The pair faces the approach and spreads out under umbrellas. Its provisional hours are 06:50–10:10 and 15:45–19:10. These are visual windows. The people use the existing street crowd limit, yield to the player and occupied spots, and never enter the service's passenger counts. Express platforms and timetables are unchanged.

The first placement rule rejected all five locations. Checking the narrow waiting area separately from the walking strip found three usable bays. Across 150 district starts, two of the first 398 fitted pairs failed a two-way walk at Beraid and Ghatarchar. The fitter now tests the actual walk in both directions before accepting a position. The final [district test](../../Unreal/Tests/StreetLife.cpp) checked 775 scheduled stop occurrences, including shared locations across services. All 398 fitted pairs passed both directions without pair overlaps on the same service. Fifteen services had no safe fit. The test measures placement at route creation. Visibility varies with the crowd.

## Checks and limitations

- The [traffic tests](../../Unreal/Tests/Traffic.cpp) exercise near and distant bodies, suspension transforms, axle envelopes, carrier bounds, school pickups, sliding panels and both terminal names. Early tests caught a CNG rear tab extending 0.002 game units beyond the body. The final tab sits inside it. The repair stripe is shorter and the boarding tab sits above the door sweep. The first direct street draw test omitted the viewport size and culled its subject. With a 1440 × 900 viewport, the hire, parked and household marker checks passed, including removal when driving. The existing tests checked 10,777 distinct ambient routes, 124 stands and 105 parking bays.
- Both rainy [Banasree approaches](../../Unreal/Tests/Banasree.cpp) covered walking, crossing, parking, the gate, tea and boarding. The destination stayed visible while the tests filled the bus, released it and stopped it again. Other checks covered 201 spawns, 18,052 drivers, 1,187 signalised junctions, 450 apartment entrances and 600 approaches to 300 guide shops. The dry and wet ordinary days completed and reloaded. The population check covered 12,614,163 IDs. All 85 Python tests passed.
- The separate packaged [seating check](passenger.jpg) recorded a pelvis height of 58.8 cm in all 40 samples. The feet rest over the footboard. Walking produced 60 planted samples, with peak drift of 0.000 cm at recorded precision across 19 level intervals. All six shared saucer grips and two dinner turns passed. These checks do not measure every fingertip or garment during motion.
- Mac Development editor and game builds passed. Space was tight. The first game link succeeded but the Xcode signing phase failed with about 519 MiB free. The incremental workflow separated linking and signing, used the generated entitlements and verified both app signatures strictly. Byte comparisons and APFS clones let identical build files share storage. The disk guard deferred the final relink until space recovered. The [build hashes](builds.json) show the executable change. The city archive and five cooked containers match G42 exactly. No bake, cook or save format change was needed.

### Open review

These observations come from development checks. Independent players still need to identify the available vehicles, read both destinations at normal distance and judge the stop sightlines in the moving crowd. Ask a Bangla reader to check the old lettering beside the new board. Local transport reviewers should check the loads, repairs, trim, waiting hours and spacing. The mark is an invented game convention.

Two historical photographs by David Stanley, [Hindu Street](https://commons.wikimedia.org/?curid=96750825) and [Water Works Road](https://commons.wikimedia.org/?curid=96750848), informed the layered canopy treatment and the idea of tying varied loads to a carrier. Both are from February 2016 and licensed under [CC BY 2.0](https://creativecommons.org/licenses/by/2.0/). The second shows a cycle cart. The roof racks are an original interpretation. No photo pixels were used. These examples cannot establish current prevalence, vehicle equipment or route schedules.

## Replay against G42

The comparison uses G42 at `ce151b982a3bffc0d83436894e7a71416e006ca4`. The same Mac with Apple M4 and 16 GiB ran the 1440 × 900 shoulder replay at 75% render scale for M4 and 100% for High. Gallery and animation captures ran separately. Timing excludes setup and screenshot intervals.

All **96 checkpoints** matched. Across 13,028 standard frames, the only recorded changes outside timing and peak memory were shoulder camera positions during the corner and return walks. The driving view, facing, field of view, traffic and moving counts, weather, clock and visible headcounts matched on every frame. The night runs matched completely. The [replay digests](replay.csv) retain the differences. They hash the ordered CSV rows as UTF-8 JSON with string values, sorted keys and no extra whitespace, dropping only `ms` and `peak_bytes`.

| Condition per profile | Steps | Corner eye changes | Return eye changes | Largest displacement in game units | Steps with different cast records |
| --- | ---: | ---: | ---: | ---: | ---: |
| Day | 1,576 | 89 | 145 | 0.2313 | 833 |
| Sunset | 1,576 | 107 | 150 | 0.3660 | 833 |
| Night | 1,576 | 0 | 0 | 0 | 0 |
| Rain | 1,786 | 51 | 106 | 0.2278 | 1,041 |

The separate native [cast traces](../../Unreal/Tests/CastTrace.cpp) include identity, outfit, pose and animation. M4 and High yielded the same cast digest in each condition. With the pairs visible, nearby walkers shifted around them and the crowd limit changed which actors were drawn. A few shop and rider records also changed. Player and named resident records matched. The existing [shoulder clearance](../../Unreal/Source/DhakaLife/FollowCamera.cpp) reacts to the actual drawn pedestrians.

A separate [native travel test](../../Unreal/Tests/TravelTrace.cpp) ran High with the G42 sources, the G43 sources and the G43 waiting pairs suppressed. For each condition, [the three motion hashes](travel.csv) matched. The test covers player position, yaw, velocity and transfer phase, the household car, shuttles, ambient traffic motion, signals and braking, and bus progress, dwell, riders, waiting and passenger counts. With the pairs suppressed the native eye trace also matched G42 exactly. The native comparison uses exact hexadecimal floats. The packaged camera counts above use the recorder's six decimal places.

## Performance

Read each pair as **G42 → G43**. [Full measurements](performance.csv) include sample counts, medians and maxima. [Stall records](stalls.csv) list every G43 frame over 50 ms. Walk covers the outdoor legs on foot. The route includes the apartment, purchase, boarding and return. The [budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass) are 25 ms for M4 and 40 ms for High route medians, 33.33 and 50 ms respectively for route and driving p95, and 4,096 MiB for both profiles. Background CPU is an estimate. Reduced intervals count entries into High's reduced effects mode.

### First complete runs

| Profile and condition | Walk p95 ms | Drive p95 ms | Route p95 ms | Route frames over 50 ms | Peak MiB | Background CPU % | Reduced intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 11.95 → 9.76 | 11.99 → 9.21 | 11.9 → 9.66 | 0 → 0 | 3882 → 3879 | 21.6 → 3.65 | — |
| High day | 14.64 → 14.59 | 14.63 → 14.59 | 14.57 → 14.54 | 0 → 0 | 3918 → 3919 | 5.03 → 6.01 | 0 → 0 |
| M4 sunset | 13.62 → 11.76 | 12.2 → 12.77 | 12.57 → 12.05 | 0 → 0 | 3963 → 3982 | 16.42 → 3.88 | — |
| High sunset | 19.66 → 19.36 | 22.33 → 21.8 | 20.46 → 19.95 | 0 → 0 | 3942 → 3940 | 20.88 → 11.84 | 0 → 0 |
| M4 night | 11.34 → 11.19 | 11.4 → 11.91 | 11.25 → 11.31 | 0 → 0 | 3907 → 3952 | 4.38 → 7.83 | — |
| High night | 25.12 → 17.74 | 30.43 → 18.79 | 25.27 → 17.95 | 3 → 0 | 4009 → 3914 | 22.01 → 4.58 | 3 → 0 |
| M4 rain | 12.48 → 12.05 | 13.54 → 13.68 | 12.46 → 12.69 | 0 → 0 | 3958 → 3925 | 4.53 → 6.79 | — |
| High rain | 22.15 → 21.13 | 22.84 → 20.97 | 22.14 → 20.95 | 8 → 0 | 4040 → 3976 | 13.54 → 4.2 | 2 → 0 |

### Scheduled repeats

| Profile and condition | Walk p95 ms | Drive p95 ms | Route p95 ms | Route frames over 50 ms | Peak MiB | Background CPU % | Reduced intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 10.63 → 10.5 | 11.24 → 9.88 | 10.8 → 10.37 | 0 → 0 | 4002 → 3643 | 4.4 → 3.76 | — |
| High day | 22.61 → 16.36 | 16.37 → 15.36 | 20.38 → 16.01 | 1 → 0 | 4032 → 3914 | 23.55 → 3.66 | 2 → 0 |
| M4 night | 12.18 → 11.33 | 13.06 → 11.91 | 12.17 → 11.44 | 0 → 0 | 3939 → 3843 | 4.43 → 4.29 | — |
| High sunset | 18.96 → 20.21 | 21.29 → 22.63 | 19.53 → 20.7 | 1 → 0 | 3946 → 3940 | 18.77 → 5.07 | 0 → 0 |
| High night | 24.6 → 22.51 | 30.24 → 24.85 | 23.54 → 22.66 | 5 → 6 | 3995 → 3997 | 33.31 → 21.77 | 1 → 2 |
| High rain | 23.81 → 24.58 | 21.63 → 24.34 | 21.85 → 24.2 | 4 → 3 | 4038 → 4107 | 43.97 → 12.16 | 5 → 2 |

### High monsoon with three CPU workers

| Profile and condition | Walk p95 ms | Drive p95 ms | Route p95 ms | Route frames over 50 ms | Peak MiB | Background CPU % | Reduced intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| High rain run-01 | 27.75 → 24.62 | 23.86 → 22.97 | 24.56 → 23.45 | 3 → 1 | 3992 → 4063 | 40.03 → 35.68 | 5 → 6 |
| High rain run-02 | 30.62 → 25.45 | 32.93 → 23.76 | 29.75 → 24.06 | 10 → 0 | 4022 → 4012 | 45.22 → 34.02 | 4 → 5 |

### What repeated

All eight first runs passed without a measured frame over 50 ms. Both loaded runs passed. The first had a 50.10 ms apartment frame and six reduced intervals. The second peaked at 42.62 ms with five reduced intervals. The smaller number of stalls relative to G42 does not establish a speedup. The background load and reduced effects varied.

Five of the six scheduled repeats met all limits. On the **High rain repeat**, recorded memory rose from 3,972 MiB on leaving the counter to 4,093 MiB at the corner. It peaked at 4,107 MiB on drive frame 1,237, **11 MiB over budget**. Three frames exceeded 50 ms, up to 143.20 ms. High night stayed within budget but had six stalls, up to 188.58 ms at the corner. The night trace contained no waiting pairs.

Two further runs without extra CPU workers checked these conditions again. High rain recorded a 21.33 ms route p95, 21.50 ms drive p95 and 4,076 MiB peak with 9.42% estimated background CPU. Its one stall was 64.39 ms at gate frame 270, the same frame as a stall in the previous repeat. High night recorded 18.80 ms, 19.93 ms and 4,052 MiB with 7.42% background CPU and no stalls. Neither follow-up entered reduced effects mode. Every repeat and loaded trace matched its G43 standard run after excluding timing and peak memory. The cause of the occasional memory spike and stalls remains open.

The gallery passed offline Chromium checks at 390 and 1,440 pixels wide. All 100 images opened at full resolution, the design key reset on view changes, and Bangla and English notes downloaded together. These automated checks do not replace player review.
