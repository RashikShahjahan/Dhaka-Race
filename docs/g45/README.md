# G45 · Time and weather

Shital Tea House changes through the day on Road 5. The gallery keeps the same camera at opening, sunset, after closing and during monsoon. The street population stays in the shot. The close shoulder views use the normal shop interaction in the rain.

| 06:15 opening | 18:28 sunset |
| --- | --- |
| [![Open counter at Shital](high-01.jpg)](high-01.jpg) | [![Sunset at Shital](high-02.jpg)](high-02.jpg) |
| **22:11 after closing** | **16:10 monsoon** |
| [![Closed shutters below the sign](high-03.jpg)](high-03.jpg) | [![Runoff and umbrellas at Shital](high-04.jpg)](high-04.jpg) |

The fixed M4 views cover [opening](m4-01.jpg), [sunset](m4-02.jpg), [after closing](m4-03.jpg) and [monsoon](m4-04.jpg). Compare G44 and G45 from the same lens at [08:00 in G44](g44-day.jpg), [08:00 in G45](high-05.jpg), [16:10 rain in G44](g44-rain.jpg) and [16:10 rain in G45](high-04.jpg).

## Street details

- The guide shutters use the existing service power curve. During normal hours the counter stays open through the last trading minute. The shutters lower over the next eight minutes and rise before opening. Friday prayers and iftar use the existing break times. Shop illumination follows the same curve. Street lamps and upstairs windows have their regular evening light.
- Shital has two shutters below the fascia and retains the painted sliding door between them. Other guide bays use one shutter. The new mesh is visual. The frontages still use the fitted door positions, walkable surfaces, stock and prices.
- Direct sun brings out the pale concrete. The arcade and shop recesses receive cooler skylight and less warm bounce from the shop fixtures. The sky and street still use the existing weather and solar cycle.
- Two canopy scallops drain to the apron. Wind biases the outlets and heavy rain adds a thinner drip between them. The same endpoints feed streaks, small splashes and rings. The road contact map interrupts wet reflections along the existing repair cuts, with less contrast under deeper water. Compare the [repair view](high-06.jpg).
- Walkers who already pause under cover can shift their weight and lean forward on different beats. Waiting passengers under cover lower the umbrella. On the pavement, the umbrella shaft stays in the hand while the canopy tilts away from the face and narrows as it crosses the near plane.

## Packaged review

The [Johnson Road turn](high-07.jpg), [Road 5 stop](high-08.jpg), [left shoulder](high-09.jpg), [right shoulder](high-10.jpg) and [closed Dasherkandi counter](high-11.jpg) extend the comparison beyond the fixed corner. The M4 gallery also covers [08:00 at Shital](m4-05.jpg), [repairs](m4-06.jpg), the [turn](m4-07.jpg), the [stop](m4-08.jpg), both shoulders ([left](m4-09.jpg) and [right](m4-10.jpg)) and [Dasherkandi](m4-11.jpg).

The first High pass placed a shutter across Shital’s name board and framed the shopkeeper from beyond the shop’s interaction range. The corrected fit puts the shutter panels below the fascia and dims the task tubes at closing. Both shoulder views approach through the normal walking path and show the shop prompt and the cup exchange. The player’s wrist moves the umbrella shaft towards the edge of the lens. Passersby still cover parts of faces and signs at the stop and on the wider Road 5 view.

The final 22 views passed the camera and weather checks. Both profiles returned the same [camera records](cameras.csv) and [shop and runoff records](details.csv). Shital’s wet view recorded three canopy outlets. Its closed view recorded two panels and zero shop power. The first captures and logs are retained under `Unreal/Saved/G45/first-high`.

**Local player review remains open.** Check whether the opening and closing states read from across the street, how long passersby interrupt the name board or faces at walking speed, and whether a first-time player finds the Johnson Road turn. Review the differences in shelter posture with Dhaka players.

## Build and simulation

The baseline is G44 at `7d96ff856dff149f19d75edf5fc0a9eeced5a97d`. The Mac Development Editor and Game built incrementally. The two staged applications passed strict signature verification. The runtime city archive and cooked containers matched G44 by SHA-256. The build reused them and retained the existing captures and caches. Transparent filesystem compression of four Unreal cache files freed enough space to pass the build guards. Each file’s contents and metadata were checked before replacement. See the [package hashes](builds.json) and [capture commands](../../Unreal/README.md#g45-time-and-weather).

All 85 Python tests passed. Native checks exercised the shop clock through the full calendar, wet repair masks, shelter pose variation, both rainy Road 5 approaches, dry and rainy full-day saves and reloads, 450 apartment entrances and 600 approaches to 300 guide storefronts. The shop behaviour test checked the G44 parcel and bag exchange, fixed feet while waiting and navigation past the stop. Population checks covered 12,614,163 IDs. Traffic checks covered 201 starts, 18,052 drivers and 1,187 signalised junctions.

The packaged animation regression recorded 60 planted samples over 19 level intervals, 0.000 cm of peak drift at the logged precision, six shared saucer grips, 40 seated frames and two dinner turns.

The [native travel digests](travel.csv) matched G44 on High in every condition, both with waiting pairs and with the waiting bays empty. They cover the player, traffic, bus service and camera. The native cast traces matched on both profiles. The [packaged frame comparison](replay.csv) separates those results from frame timing and peak memory.

## Performance

The Road 5 shoulder route ran on the same 16 GiB Apple M4 at 1440 × 900, with M4 at 75% scene resolution and High at 100%. Each run used a fresh process. Timing excludes setup and screenshot intervals. The [existing limits](../banasree.md#provisional-budgets-for-the-next-graphics-pass) apply to route median, route and drive p95, and peak memory. See the [G44 timings](../g44/performance.csv), [G45 timings](performance.csv), [individual slow frames](stalls.csv) and [High rain memory by leg](rain.csv).

All **13,028 packaged steps and 96 checkpoints** matched G44 after removing frame timing and peak memory. All eight first runs passed their budgets and recorded zero frames over 50 ms. G44 recorded 70 over those eight runs. The host load differed between sessions. Treat the results as observations on this machine.

The ten reruns matched the first G45 frame records under the same exclusions. **All 18 G45 runs passed budget.** None recorded a measured frame over 50 ms, including the two High rain runs with three background compression workers. The loaded G44 runs recorded nine and 18 such frames.

| High rain series | G44 → G45 route p95 ms | G44 → G45 drive p95 ms | G44 → G45 frames over 50 ms | G44 → G45 peak MiB |
| --- | ---: | ---: | ---: | ---: |
| First | 28.15 → 20.66 | 26.26 → 20.78 | 20 → 0 | 3973 → 3978 |
| Loaded 1 | 28.08 → 25.00 | 28.53 → 26.30 | 9 → 0 | 4006 → 4057 |
| Loaded 2 | 31.22 → 23.75 | 27.33 → 24.19 | 18 → 0 | 3983 → 4007 |
| Repeat | 25.08 → 21.33 | 26.21 → 21.44 | 1 → 0 | 4071 → 3970 |
| Follow-up | 26.38 → 21.13 | 35.41 → 21.31 | 16 → 0 | 4011 → 3979 |

The slowest measured loaded G45 frame took 38.83 ms. The first loaded run peaked at **4,057.30 MiB** on the walk, leaving **38.70 MiB** against the 4,096 MiB limit. The second peaked on the drive. Estimated background CPU was 32.61% and 32.69% for G45, compared with 42.56% and 49.40% for G44. Intermittent rain stalls and memory limits still warrant observation during local play.
