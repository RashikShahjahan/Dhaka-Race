# G40 · People

[Try the face matching exercise](index.html) before opening the answer key. [Repeat the packaged checks](../../Unreal/README.md#g40-people) or inspect the [camera records](cameras.csv) and [build hashes](builds.json).

[![Three neighbours at the tiled gate on Road 5](high-day-01.jpg)](high-day-01.jpg)

## From the gate to the bus stop

Find each neighbour again after the group changes order. Try the M4 view first. Then compare the rain and daylight views at full size. Which feature helped you recognise each person? Did you have to rely on a shirt colour?

| Place | High at 08:00 | High in rain at 16:10 | M4 in rain |
| --- | --- | --- | --- |
| Tiled gate | [Morning](high-day-01.jpg) | [Rain](high-rain-01.jpg) | [Rain](m4-rain-01.jpg) |
| Shital Tea House | [Morning](high-day-02.jpg) | [Rain](high-rain-02.jpg) | [Rain](m4-rain-02.jpg) |
| Uttara bus stop | [Morning](high-day-03.jpg) | [Rain](high-rain-03.jpg) | [Rain](m4-rain-03.jpg) |
| Seated | [Morning](high-day-06.jpg) | [Rain](high-rain-06.jpg) | [Rain](m4-rain-06.jpg) |

<details>
<summary>Who is who, from left to right?</summary>

| View | Left | Centre | Right |
| --- | --- | --- | --- |
| Gate | Runa Hasan | Sajid Sarker | Sajid Akter |
| Counter | Sajid Sarker | Sajid Akter | Runa Hasan |
| Bus stop and chairs | Sajid Akter | Runa Hasan | Sajid Sarker |

Runa is 31 and wears design 8. Sajid Sarker is 48 and wears design 11. Sajid Akter is 74 and wears design 49. The second trio is Raihan Hasan, Tithi Ahmed and Kamal Das, aged 62, 67 and 62.

</details>

These are controlled studies. The gallery clears other pedestrians and their props, places existing residents at the camera target and holds a pose. It uses the G14 bus queue and three existing café chairs for the seated study. The normal game keeps its existing schedules, stops and furniture. The last three views keep the ordinary street population.

## What changed

The [cast](../../Unreal/Source/DhakaLife/Cast.h) still supplies the complexion, garment layers, glasses and hair masses. The [adult variations](../../Unreal/Source/DhakaLife/CastTraits.h) use the actor number, age and design. A resident uses the same number at dinner and outdoors. A pavement walker uses the age of the existing profile. Shop and adult street extras without a recorded age get a stable visual age. These values never enter a save.

- The lower jaw broadens or narrows below the eyes. The fringe lifts near the temples and the rims change height around the bridge. Brows vary in weight and angle. The expressions still drive the lids, cheeks and jaw.
- Silver follows the painted locks, with more colour at the temples. Fine creases fade at distance. Faces with an existing full beard keep it. Other adult designs can show a jaw shadow, moustache or shorter beard.
- Torso width tapers back to the original mesh above the hips and at the collar. The extra lean eases off during a reach or stair step. Seated people, riders and sleepers keep their original posture controls. The detail blend removes these offsets before walkers share a distant pose.
- Player, family, remote and wardrobe preview looks keep their existing controls. The pupil and cricket groups receive no new adult cues. The existing outfits and selection rules are unchanged. Wardrobe work belongs to G41.

**Reference limits.** The designs use the game's original faces and existing seven-colour skin palette. No third-party portraits, street imagery or sampled skin colours were imported. These art choices are provisional. Any local portrait, walking or colour study needs willing adult volunteers, explicit agreement on use, retention and deletion, and private storage. Use consistent daylight and a neutral card for palette review. Only original composite designs belong in the game. Independent recognition and local review are open.

## Visual review

| High in daylight | Original settings | G40 |
| --- | --- | --- |
| Stance and build | [Gate](high-originalday-01.jpg) | [Gate](high-day-01.jpg) |
| Speaking and smiling | [Tea counter](high-originalday-02.jpg) | [Tea counter](high-day-02.jpg) |
| Glance to the side | [Bus stop](high-originalday-03.jpg) | [Bus stop](high-day-03.jpg) |
| Brows, temples and beard | [![Three faces before the pass](high-originalday-04.jpg)](high-originalday-04.jpg) | [![Grey curls, a silver bun and a close beard](high-day-04.jpg)](high-day-04.jpg) |
| Blink in shade | [Under the awning](high-originalday-05.jpg) | [Under the awning](high-day-05.jpg) |
| Spectacle rims | [Portrait](high-originalday-11.jpg) | [Portrait](high-day-11.jpg) |

**Light and expression.** The six subjects cover five original skin swatches, including the lightest and darkest. In the daylight gate view I could pick out Runa's eyes and red forehead mark, Sajid Sarker's low frames and beard, and Sajid Akter's silver parting. Those cues remained visible when the order changed in the shaded counter and rainy bus views. I could see the open mouth and teeth at the counter, the sideways gaze at the stop and Tithi's closed lids under the awning. The skin fill keeps the shading gentle here. In [deeper shade at dinner](Glance.jpg) the eyes were still visible but it was harder to read the left diner's mouth. Check [the reply](Reply.jpg) as well.

Compare the second trio in [open light](high-day-04.jpg) and [counter shade](high-day-05.jpg), then with rain on High [outside](high-rain-04.jpg) and [under cover](high-rain-05.jpg) and on M4 [outside](m4-rain-04.jpg) and [under cover](m4-rain-05.jpg). The fine moustache comes close to the smile at this scale. The grey at the temples and the silhouette are easier to follow than the small lines around the eyes.

**Distance.** Follow Sajid Sarker down the pavement. At 90 pixels I could locate the coral shirt but could not confidently identify a face. By 281 pixels the dark rims and beard read together. The forced portrait pair magnifies the faceted rims and hair on the cheaper mesh. Both retain the beard, eye placement and parting. These stills sample the blend. Look for a sudden jump during a continuous walk on each profile.

| Projected height and detail | High in daylight | High in rain | M4 in rain |
| --- | --- | --- | --- |
| 90 px · 0% | [Far](high-day-07.jpg) | [Far](high-rain-07.jpg) | [Far](m4-rain-07.jpg) |
| 152 px · 28.5% | [Approach](high-day-08.jpg) | [Approach](high-rain-08.jpg) | [Approach](m4-rain-08.jpg) |
| 281 px · 100% | [Near](high-day-09.jpg) | [Near](high-rain-09.jpg) | [Near](m4-rain-09.jpg) |
| Forced distant mesh | [High](high-day-10.jpg) · [M4 daylight](m4-day-10.jpg) | [High](high-rain-10.jpg) | [M4](m4-rain-10.jpg) |
| Forced detailed mesh | [High](high-day-11.jpg) · [M4 daylight](m4-day-11.jpg) | [High](high-rain-11.jpg) | [M4](m4-rain-11.jpg) |

**Seating and movement.** The three seated figures stay aligned with the café chairs. Runa's folded skirt covers her knees and both shoes remain visible. The held sit pose leaves the hands raised above the lap. Compare with [a passenger on the cycle](Passenger.jpg) and [the shared saucer](Saucer.jpg). The packaged G8 checks passed 60 planted samples, six shared grips and 40 seated frames. The level-ground check found 0.000 cm peak foot drift at the recorder’s precision across 19 intervals. Both dinner conversation turns passed.

**Ordinary groups.** In Old Dhaka, the silver bun and short grey cut distinguish two people at tea. In rain, umbrellas obscure much of the waiting group. Both guards wear the existing cap and glasses, so the resemblance is still strong. Check how often a familiar face seems to repeat on a longer walk.

| Street | High in daylight | High in rain | M4 in rain |
| --- | --- | --- | --- |
| Old Dhaka | [Tea](high-day-12.jpg) | [Tea](high-rain-12.jpg) | [Tea](m4-rain-12.jpg) |
| Gulshan | [Guard](high-day-13.jpg) | [Guard](high-rain-13.jpg) | [Guard](m4-rain-13.jpg) |
| Hatirjheel | [Guard](high-day-14.jpg) | [Guard](high-rain-14.jpg) | [Guard](m4-rain-14.jpg) |

The first gallery put two approach cameras behind a building, clipped the shoes and left the centre subject low in one close-up. The revised views look along the walking strip, frame the feet and use the same ground position at the counter. The final 112 packaged images cover 14 views, two lighting conditions, both profiles and the original and revised settings. Camera, weather, traffic and cast records matched between settings. The original settings disable G40 in the same executable. The timed comparison below uses separate builds.

I checked the [recognition exercise](index.html) at widths of 390 and 1440 pixels, including correct and incorrect choices, scoring and reset. Its three choices use cropped views of the game. They only test this small group. The observations above come from image inspection. Independent players have yet to try the exercise or identify a familiar person in the moving crowd.

## Checks against G39

All 83 Python tests passed, including the city rebakes and a test that rejects a changed design, pose or detail transition. Native C++20 tests ran with warnings treated as errors against the unchanged city archive.

- The [street test](../../Unreal/Tests/StreetLife.cpp) examined 8,871 adult profiles, compared the eligible residents among the first 150 IDs in standing and seated poses, and checked all six street groups. The motion tests exercised five groups of each kind and checked 725 pairs in dry and wet conditions.
- The native city and population tests covered the wardrobe and portraits, input and saves, 201 spawns, 450 apartment entrances, 600 guide-shop approaches and 12,614,163 population IDs. Both rainy approaches passed entry, walking, crossing, parking and boarding. The dry and rainy days reached the next morning and reloaded.
- A local native trace linked against the G39 and G40 objects separately. The two [streams of character records](cast.csv) matched for every condition and profile, totalling 1,089,548 draws over 13,028 steps per version. The digest covers frame and minute, actor role and number, design, cloth and trim colours, hair choice, clip, bag, carry, origin, yaw, stride phase, blink and smile. It excludes the new rendering parameters.
- The Mac Development game and editor built successfully. Unreal regenerated the shared materials. The four unrelated outputs were restored before cooking. With limited space, the cook used `-SkipZenStore` and wrote all 692 packages to disk. The final camera adjustments used an incremental executable rebuild. Both Mac apps passed strict signature checks and matched on executable, archive and all five packaged content files. See [G39 and G40 hashes](builds.json).

## Packaged Road 5 replay

All 13,028 steps matched the packaged G39 build at `4622774d` across the eight standard runs. I compared every field except frame time and peak memory. This includes the camera, weather, traffic, moving vehicles, people counts and checkpoint sequence. The recorder also prints differences from the historical G1 checkpoints. Those differences were already present in G39.

I used a 16 GiB Apple M4 at 1440 × 900, the shoulder camera and separate processes for each run. M4 renders at 75% and High at 100%. The [measurements](performance.csv) include walk and drive medians, p95, peaks, frames over 16.67, 33.33 and 50 ms, background CPU estimates and High reduced effects intervals. The [stall list](stalls.csv) includes the apartment, counter and other indoor sections too.

### First runs

Each pair gives G39 → G40. Frame times are 95th percentiles in milliseconds. Compare [G39 measurements](../g39/performance.csv) and [G39 stalls](../g39/stalls.csv).

| Profile | Light | Outdoor walk | Drive | Whole route | Frames over 50 ms | Peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| M4 | Day | 9.82 → 18.41 | 10.06 → 15.89 | 9.79 → 16.92 | 0 → 1 | 3956 → 3851 |
| M4 | Sunset | 16.32 → 20.61 | 26.74 → 30.03 | 18.98 → 21.53 | 0 → 2 | 3852 → 3852 |
| M4 | Night | 15.24 → 23.33 | 12.07 → **33.85** | 13.18 → 23.33 | 0 → 5 | 3821 → 3832 |
| M4 | Monsoon | 12.25 → 18.45 | 13.88 → 15.38 | 13.19 → 15.90 | 0 → 4 | 3828 → 3834 |
| High | Day | 15.02 → 17.55 | 15.26 → 16.99 | 15.03 → 17.33 | 0 → 1 | 3886 → 3895 |
| High | Sunset | 20.14 → 25.22 | 22.80 → 20.99 | 20.68 → 23.69 | 0 → 5 | 3917 → 4052 |
| High | Night | 18.83 → 21.00 | 20.12 → 21.97 | 19.25 → 21.01 | 1 → 1 | 3902 → 4015 |
| High | Monsoon | 26.47 → 25.05 | 26.77 → 24.35 | 26.34 → 24.49 | 3 → 7 | 3951 → 4021 |

**Seven of eight passed.** M4 night driving exceeded the 33.33 ms limit by 0.52 ms. All route medians, route p95 values and memory peaks met the [profile limits](../banasree.md#provisional-budgets-for-the-next-graphics-pass). High entered reduced effects once in daylight, three times at sunset, never at night and four times in rain.

G40 had 26 standard frames over 50 ms, up from four in G39. Route p95 increased in seven of eight comparisons. Estimated background CPU was higher in six of eight, including M4 night at 23% against 7%. These runs show worse frame pacing. They cannot isolate how much the new material contributed. Stable 30 fps remains unverified.

### High monsoon with three CPU workers

| Run | Walk / drive p95 (ms) | Route p95 (ms) | Frames over 50 ms | Peak MiB | Background CPU | Reduced effects intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| G39 first | 25.72 / 24.95 | 24.92 | 0 | 3673 | 35% | 6 |
| G39 second | 30.94 / 24.26 | 29.12 | 6 | 3892 | 46% | 4 |
| G40 first | 30.95 / 47.94 | 35.68 | 31 | 3943 | 47% | 3 |
| G40 second | 28.16 / 27.95 | 27.02 | 5 | 3955 | 38% | 3 |

Both G40 runs matched G39's High rain replay and met the High limits. In the first run 26 of 31 stalls occurred while driving, including a 212 ms pause at frame 1388. The longest pause in the second was 162 ms at boarding, frame 839. Frame 997 on the drive exceeded 50 ms in both G39 and G40 on the second loaded run. Stalls under load remain open.

### Follow-up runs

Each repeat matched the same 1,576 G39 steps and passed the profile limits. None of the 14 timed launches needed a startup retry. Xcode reported a CoreDevice plug-in load failure during the Mac build, which completed successfully. The packaged logs warned about registration of the CSV profiler toolset. The Road 5 recorder wrote complete frame logs for every run.

| Repeat | Walk / drive p95 (ms) | Route p95 (ms) | Frames over 50 ms | Peak MiB | Background CPU | Reduced effects intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M4 day | 18.88 / 16.08 | 17.25 | 0 | 3867 | 22% | — |
| High day | 19.29 / 17.70 | 18.70 | 2 | 3894 | 8% | 1 |
| M4 night | 30.88 / 19.07 | 23.95 | 11 | 3899 | 30% | — |
| High sunset | 24.02 / 21.24 | 22.96 | 0 | 3914 | 12% | 2 |

The daylight pauses at the counter on M4 and on the return walk on High fell from 80 to 7 ms at frame 447 and 162 to 18 ms at frame 1351 respectively. High daylight still stalled at the gate and later on the return walk. High sunset fell from 93 to 38 ms at the gate at frame 270.

The M4 night drive improved from 33.85 to 19.07 ms p95. Frame 1192 fell from 131 to 18 ms. The repeat had 11 stalls on foot, including 175 ms at boarding. The first drive miss and the later walking stalls both need follow-up.

Run these after the [standard checks](../../Unreal/README.md#g40-people) from the Unreal directory with fresh output paths.

```sh
python3 capture-g1.py --shoulders --condition day --output Saved/G40/repeat
python3 capture-g1.py --shoulders --profile M4 --condition night --output Saved/G40/repeat-night
python3 capture-g1.py --shoulders --profile High --condition sunset --output Saved/G40/repeat-sunset
```
