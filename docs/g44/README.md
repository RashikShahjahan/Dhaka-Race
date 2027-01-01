# G44 · Street behaviour

[Watch lunch in Dasherkandi](index.html) · [Open the film](lunch.mp4) · [Reproduce the checks](../../Unreal/README.md#g44-street-behaviour)

The shopper looks into the fruit display, walks back to the counter, takes a parcel with the right hand and walks away with the bag in the left. At **3.85 seconds** both palms are under the box. Try following one shoe through the pause. Then compare the gap beside the shaded pair in Old Dhaka with the waiting space on Road 5 in the rain.

## What changed

- [The meal visit](../../Unreal/Source/DhakaLife/ShopActivity.h) follows the existing seven-second serving clock. The shopper leaves at 2.40 seconds, stops 0.45 game units along the display at 3.95, turns back at 5.10 and reaches the counter at 6.65. The seller stays put. The right hands share the box from 0.95 to 1.26 on the next beat. The box still fades out after the transfer. The bag stays attached throughout. This short looping departure ends at the window.
- **47 of 150 staffed meal counters** have a stocked side, level paving and space for the walk clear of the neighbouring doors. Others keep the stationary exchange. Tea keeps its saucer routine. These are visual actors. A real order still uses the existing prices, opening hours, stock and saved purchase.
- [Street placement](../../Unreal/Source/DhakaLife/World.cpp) gives a nearby resident ordering at a shop priority. Otherwise, adjacent shopfronts share a stable choice of whether to leave space empty. Of 138,691 frontage candidates, 34,717 fell in quiet areas and 7,822 could fit a shaded pair. These are layout counts before visibility, opening hours and crowd limits. Companions stand back from each sign on the keeper's side of the entrance. Apartment gates and local guide stops are excluded.
- At [bus stops](../../Unreal/Source/DhakaLife/StreetLife.cpp), two people look up the incoming lane at different times. Their standing positions, wet-weather spacing and service schedule stay fixed. G43's two-way passing checks still fit 398 of 775 stop occurrences across 150 district starts. Fifteen starts have no fitting pair.

## What the package showed

The first Banasree take sent the shopper to the blank half of a two-sided frontage. The paused close-up also carried over the last walking pose. The final fit excludes the bare side, and the inspection camera resets the pose on that cut. The corrected Dasherkandi take runs continuously through the first four views. View five is a separate paused inspection.

The [film](lunch.mp4) shows frames 22–144 at 20 fps, omitting the opening lighting adjustment. The gallery has twelve [views](cameras.csv) per weather and profile, including four instants at one camera. The lunch study hides nearby passers for the first five views. A separate High run kept them. All other street views keep the usual crowd. In Banasree a passer partly obscures the resting group. Old Dhaka and Gulshan give clearer views.

**Six complete takes** covered M4 and High in daylight and rain, plus High with passers in both conditions. The [contact results](contacts.csv) were the same in each.

| Check per 144-frame take | Result |
| --- | --- |
| Shared parcel, seven samples | Maximum error from either palm to the box centre was 0.006 cm. Both palms faced up. |
| Bag, all 144 frames | The bag origin matched the six-centimetre offset from the left hand. This checks the attachment point. Finger contact still needs visual review. |
| Planted ankles, 424 comparisons | Maximum drift was 0.0001 cm against the first sample of each planted interval. |

The [ankle trace](feet.csv) was byte-identical across takes. Buyer 1 is the shopper. The trace records socket positions in Unreal coordinates. Divide displacements by character scale for rig centimetres. [The checker](../../Unreal/capture-g44.py) skips walking and resets each foot's anchor when it lifts to finish a step. It still checks the planted foot while the other closes. The separate G8 regression recorded 60 planted samples over 19 level intervals with 0.000 cm reported peak drift, six shared saucer samples, 40 seated frames and two dinner turns.

Offline Chromium checks at widths of 390 and 1,440 pixels covered all 48 images, the four video seek points, wraparound navigation, separate notes for each view and a combined Bangla and English download.

**Player review remains open.** Ask Dhaka players to point out who is shopping, resting and waiting, find a clear path to the door and judge the footwork, release, departure and street spacing at normal speed. Check whether umbrellas obscure the queue and whether the repeated return to the display feels natural. The G43 Gulshan stand sightline and independent transport review remain open too.

## Build and simulation

The Mac Development Editor and Game builds ran incrementally with the existing city and cooked content. Both app signatures passed strict verification. Only the executable changed among the [package hashes](builds.json). The native checks reused compiled objects and the verified city archive. The Python suite passed all 85 tests.

The [street test](../../Unreal/Tests/ShopActivity.cpp) covers the fitting rules, dry and rainy service at 13:25, the original service clock, stock, bag and parcel counts, and the walk in both directions. The shopper held position and phase for five paused ticks and resumed on the next tick. Both waiting passengers turned their heads during a full cycle while keeping their feet and body headings fixed. The gameplay suites covered 450 apartment entrances, 600 approaches to 300 local guide shops, dry and rainy day saves and reloads, both rainy Road 5 approaches, boarding and the drive home. Population checks covered 12,614,163 IDs. Traffic checks covered 201 starts, 18,052 drivers, 1,187 signalised junctions, 10,777 ambient routes, 124 stands and 105 parking bays.

### Comparison with G43

The baseline is `376d51a134f5addf593c3d12813f624a740470cc`. Across [13,028 packaged steps](replay.csv), **94 of 96 checkpoint records matched** after omitting timing and peak memory. Both exceptions were the night handoff at frame 401, once per profile. The camera position moved by 0.017 game units. Direction and headcount matched at those checkpoints.

- Across each profile the shoulder camera position changed on 274 day, 337 sunset, 318 night and 206 rain frames, up to 0.5401 game units. All driving camera records matched. The only other changed field was the visible count at night frame 1325 (112 to 110) and rain frame 717 (114 to 113).
- [Travel hashes](travel.csv) matched G43 exactly in all four High conditions, with the waiting pairs present and again with those bays empty. These cover player motion, traffic, driver indicators and bus service, including dwell and riders. The different camera hashes record how the existing shoulder camera responds to the crowd.
- Native cast records changed on 1,141 of 1,576 steps in each dry condition and 1,351 of 1,786 in rain. Most differences involved shop staff and passing walkers. A check for changed resident draws flagged resident 8123 at night step 715. Both builds drew the resident at 714, only G44 at 715 and neither at 716. The eye moved while the resident stayed in place. A separate comparison of all night travellers' IDs, positions, directions, activities, journey legs, due times and designs produced the same SHA-256 in both builds, `098779524f54b80cb9bc45ce7a939058acbb386c246b9e91a8eca89f230fe450`.

## Performance

The same Apple M4 Mac with 16 GiB ran the 1440 × 900 shoulder replay at 75% scale on M4 and 100% on High. The gallery and contact studies ran separately. Timing excludes setup and screenshot intervals. [Budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass) limit route median to 25 ms on M4 and 40 ms on High, route and drive p95 to 33.33 and 50 ms respectively by profile, and peak memory to 4,096 MiB on both.

Read each pair as **G43 → G44**. Walk covers outdoor legs on foot. Route includes the apartment, purchase, boarding and return. CPU estimates background load. Reduced counts entries into High's reduced effects mode. See the [G43 measurements](../g43/performance.csv), [G44 measurements](performance.csv) and [individual G44 stalls](stalls.csv).

### First runs

| Run | Walk p95 ms | Drive p95 ms | Route p95 ms | Frames over 50 ms | Peak MiB | CPU % | Reduced |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 9.76 → 13.08 | 9.21 → 12.6 | 9.66 → 12.84 | 0 → 0 | 3879 → 3943 | 3.65 → 10.69 | – |
| High day | 14.59 → 27.76 | 14.59 → 20.58 | 14.54 → 24.71 | 0 → 9 | 3919 → 4040 | 6.01 → 33.87 | 0 → 4 |
| M4 sunset | 11.76 → 18.51 | 12.77 → 17.8 | 12.05 → 17.63 | 0 → 0 | 3982 → 3880 | 3.88 → 24.21 | – |
| High sunset | 19.36 → 37.18 | 21.8 → 30.46 | 19.95 → 31.38 | 0 → 26 | 3940 → 4062 | 11.84 → 34.47 | 0 → 5 |
| M4 night | 11.19 → 15.51 | 11.91 → 13.32 | 11.31 → 14.18 | 0 → 1 | 3952 → 3929 | 7.83 → 16.86 | – |
| High night | 17.74 → 31.94 | 18.79 → 28.55 | 17.95 → 28.81 | 0 → 14 | 3914 → 4006 | 4.58 → 31.36 | 0 → 4 |
| M4 rain | 12.05 → 13.63 | 13.68 → 14.28 | 12.69 → 13.83 | 0 → 0 | 3925 → 3928 | 6.79 → 11.88 | – |
| High rain | 21.13 → 36.64 | 20.97 → 26.26 | 20.95 → 28.15 | 0 → 20 | 3976 → 3973 | 4.2 → 29.16 | 0 → 3 |

### High rain with three CPU workers

| Run | Walk p95 ms | Drive p95 ms | Route p95 ms | Frames over 50 ms | Peak MiB | CPU % | Reduced |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| High rain 01 | 24.62 → 29.53 | 22.97 → 28.53 | 23.45 → 28.08 | 1 → 9 | 4063 → 4006 | 35.68 → 42.56 | 6 → 3 |
| High rain 02 | 25.45 → 34.34 | 23.76 → 27.33 | 24.06 → 31.22 | 0 → 18 | 4012 → 3983 | 34.02 → 49.4 | 5 → 3 |

### Scheduled repeats

| Run | Walk p95 ms | Drive p95 ms | Route p95 ms | Frames over 50 ms | Peak MiB | CPU % | Reduced |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 night | 11.33 → 22.42 | 11.91 → 16.08 | 11.44 → 17.37 | 0 → 7 | 3843 → 3927 | 4.29 → 22.16 | – |
| M4 day | 10.5 → 19.17 | 9.88 → 16.6 | 10.37 → 17.39 | 0 → 0 | 3643 → 3850 | 3.76 → 22.64 | – |
| High day | 16.36 → 18.5 | 15.36 → 17.75 | 16.01 → 18.09 | 0 → 1 | 3914 → 4082 | 3.66 → 11.48 | 0 → 1 |
| High sunset | 20.21 → 35.76 | 22.63 → 31.03 | 20.7 → 33.53 | 0 → 18 | 3940 → 4043 | 5.07 → 36.57 | 0 → 3 |
| High night | 22.51 → 27.97 | 24.85 → 21.89 | 22.66 → 22.99 | 6 → 15 | 3997 → 3944 | 21.77 → 23.18 | 2 → 1 |
| High rain | 24.58 → 25.24 | 24.34 → 26.21 | 24.2 → 25.08 | 3 → 1 | 4107 → 4071 | 12.16 → 21.97 | 2 → 5 |

### Follow-ups without added workers

| Run | Walk p95 ms | Drive p95 ms | Route p95 ms | Frames over 50 ms | Peak MiB | CPU % | Reduced |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| High rain | 21.54 → 24.05 | 21.5 → 35.41 | 21.33 → 26.38 | 1 → 16 | 4076 → 4011 | 9.42 → 23.95 | 0 → 2 |
| High night | 18.42 → 23.99 | 19.93 → 24.76 | 18.8 → 23.52 | 0 → 8 | 4052 → 4035 | 7.42 → 23.02 | 0 → 1 |

### What the budgets miss

All 18 runs met the limits. All ten reruns matched the corresponding first G44 trace exactly after excluding timing and peak memory. **Stalls got worse.** The eight first runs had 70 measured frames over 50 ms, up from zero on G43. The largest was 327.42 ms at High sunset gate frame 275. Loaded High rain had nine and 18 stalls, up from one and zero. Even without the extra workers the High rain follow-up had a 202.72 ms driving frame. Estimated background CPU was higher for every comparison. High also changed effects levels during replay. The measurements leave the cause of the slowdown open.

**High rain memory** stayed within budget on all five passes. [Peak readings by leg](rain.csv) show the G43 repeat hitting 4,106.64 MiB on drive frame 1237. G44's corresponding repeat reached 4,042.07 MiB by the end of the drive and 4,070.67 MiB on return frame 1700. The follow-up peaked at 4,011.22 MiB. The highest G44 reading overall was 4,082 MiB during the High day repeat. Headroom remains small and these runs cannot establish that the prior spike is resolved.

### Native timing cross-check

[Sixteen native passes](native.csv) used the same High shoulder inputs and city archive, timing only `Game::tick` with a steady clock, without Unreal rendering. For rain and sunset the order was G43, G44, G44, G43, then the reverse order with thread CPU readings from `CLOCK_THREAD_CPUTIME_ID` around each tick. The table retains run order. All 1,786 rain or 1,576 sunset steps are included in each pass.

The first G44 rain pass had one 70.66 ms tick. The next three G44 rain maxima were below 9 ms. In the instrumented sunset pass, six G44 ticks took 51.59–101.69 ms of elapsed time while using only 3.02–4.91 ms of thread CPU. The slowest was step 1541 with 4.25 ms of CPU time. The next G44 sunset pass peaked at 7.86 ms. G43 had no native ticks over 50 ms. Most of the elapsed time in those six cases was spent off CPU. This comparison cannot identify the cause of the packaged stalls or exclude a performance regression.
