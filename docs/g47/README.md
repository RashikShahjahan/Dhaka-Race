# G47 · Check the cost before rollout

The technical comparison is complete. **Citywide rollout can proceed with G48.** The G46 Dhaka player review moves to G59. [Player review](../g46/README.md#dhaka-player-review) · [Reproduce the packaged checks](../../Unreal/README.md#g47-pilot-performance)

## Fixed pilot cameras

| Camera | What it covers |
| --- | --- |
| Mirpur junction, G46 view 7 | The interchange under the elevated deck. This had the most vehicles in the G46 daylight camera records. |
| Into the lane, G46 view 5 | The Shankhari Bazar shop lane past the Johnson Road turn, with projecting bays and closely spaced storefronts. |
| Aftabnagar open, G46 view 14 | The long view across the open ground towards the apartment skyline. |

The packaged profiler uses the G46 gallery with lettering hidden. It records the camera basis, 45° vertical field of view, clock, rain and traffic. High uses 100% scene resolution and M4 uses 75%, both at 1440 × 900. Each camera holds for 36 frames. Frames 1–12 cover the cut and asset preparation. Frames 13–32 measure the settled view, with four more frames before the next cut. Visual captures run in separate processes.

Unreal CSV records GPU shadow time, crowd submission time, shared and deferred walker poses, road mesh builds and renderer-side geometry preparation. A road mesh build on a camera cut measures work to populate the new location. Normal driving preparation is checked separately. Counter timings can overlap, and asynchronous GPU timing can lag the game thread.

The Metal profiler advertised draw and primitive counters but returned zero throughout the first High daylight run. The geometry pass counts mesh sections and triangles whose bounds intersect the main camera frustum. An instanced section contributes once for the batch and once per intersecting instance to the triangle count. These counts estimate the visible workload before occlusion or GPU rejection. They exclude weather, additional passes and screen-space draws. Their sampling pass is separate from timing.

The G35 and G47 packages ran in separate processes on the same Apple M4. The repeat reversed the build order. All 24 pairs match the recorded camera position, forward and up vectors, field of view, clock, rain and traffic counts. The Old Dhaka rain view submitted 57 people on G35 and 56 on G47. Metal’s draw and primitive columns were zero in both builds, so the batch and triangle comparison uses the separate frustum passes. [Paired cameras and workloads](g35-g47-cameras.csv) · [First and repeated timings](g35-g47-pilot.csv) · [Original G47 measurements](pilot.csv)

| First daylight pass | Sections, G35 → G47 | Triangles, G35 → G47 | High frame p95 | M4 frame p95 | Road meshes at cut, both builds |
| --- | ---: | ---: | ---: | ---: | ---: |
| Mirpur junction | 169 → 179 | 743,959 → 789,099 | 13.48 → 14.70 ms | 8.47 → 8.84 ms | 49 |
| Into the lane | 189 → 194 | 752,710 → 837,238 | 12.01 → 11.67 ms | 9.31 → 9.31 ms | 0 |
| Aftabnagar open | 37 → 37 | 31,120 → 31,120 | 9.23 → 8.55 ms | 8.91 → 8.82 ms | 21 |

Mirpur prepared the most road tiles at the cut. Its first-pass road generation took 10.48–12.52 ms on G35 and 10.04–11.09 ms on G47 across both weather conditions and profiles. None of the three views built a road tile in the settled windows. Mirpur’s High daylight crowd p95 went from 1.38 to 1.77 ms and its shadow p95 from 1.62 to 1.66 ms. The Old Dhaka lens shared a median of 16 background walker poses in daylight and five in rain on both packages. In rain, Old Dhaka and Mirpur each added sections while submitting fewer frustum triangles. Aftabnagar’s section and triangle counts matched across all conditions.

Mirpur daylight frame p95 increased by 0.37 ms on the first M4 pass and 1.91 ms on its repeat (8.61 to 10.52 ms). On High, the 1.22 ms daylight increase was absent on repeat at 13.33 ms on both builds. High monsoon Mirpur was 2.39 ms faster on the first G47 pass and 0.13 ms faster on the repeat. The highest settled G47 p95 across the pilots was 14.70 ms. These results and the release replays supported keeping the pilot details for player review.

The G35 control was rebuilt and signed in an isolated tree from `902f86b1df0c90e0625c412a929073630c6f1226`. All 91 tracked content files match the commit. The city archive and two global containers match the historical package hashes. The instrumented executable and the three project containers have new hashes from the fresh build and cook. The patch enables the same pilot preview and counters on the G35 code and city. It leaves the G47 wholesale inset out of the G35 preview. The original Road 5 film and timing records retain their original package identity. [Baseline patch](g35-profiler.patch) · [Original and rebuilt package hashes](g35-rebuild.json)

The separate G47 visual pass matched all 64 G46 camera, clock, weather and traffic records. Rebuilt G35 stills use the paired timing cameras and were captured in separate processes. The Old Dhaka comparison shows the revised shop thresholds and shutters next to the near pedestrians. Mirpur retains the viaduct sightline through the crowd, and Aftabnagar retains the open view to the skyline. [G47 visual camera records](visual-cameras.csv) · [G46 scenes and controls](../g46/README.md#comparisons)

| Pass | Shankhari Bazar | Mirpur | Aftabnagar |
| --- | --- | --- | --- |
| G35 High daylight | [Lane](g35-views/high-day/05.jpg) | [Junction](g35-views/high-day/07.jpg) | [Open plot](g35-views/high-day/14.jpg) |
| G47 High daylight | [Lane](views/high-day/05.jpg) | [Junction](views/high-day/07.jpg) | [Open plot](views/high-day/14.jpg) |
| G47 High monsoon | [Lane](views/high-rain/05.jpg) | [Junction](views/high-rain/07.jpg) | [Open plot](views/high-rain/14.jpg) |
| G47 M4 daylight | [Lane](views/m4-day/05.jpg) | [Junction](views/m4-day/07.jpg) | [Open plot](views/m4-day/14.jpg) |
| G35 M4 monsoon | [Lane](g35-views/m4-rain/05.jpg) | [Junction](g35-views/m4-rain/07.jpg) | [Open plot](g35-views/m4-rain/14.jpg) |
| G47 M4 monsoon | [Lane](views/m4-rain/05.jpg) | [Junction](views/m4-rain/07.jpg) | [Open plot](views/m4-rain/14.jpg) |

## Release checks

Release timing uses the Road 5 shoulder replay with the same checkpoint records and time sampling windows as G46. The timing process disables screenshot readback. The budget is 25 ms route median and 33.33 ms route and drive p95 on M4, or 40 ms and 50 ms on High. Both profiles cap peak process memory at 4,096 MiB. First results, repeats and diagnostic runs are retained separately. [Road 5 budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass)

Normal Road 5 replays from the rebuilt G35 package matched the original G35 recordings for M4 daylight and High monsoon. Across the first runs, the monsoon repeat and the separate monsoon diagnostic, all 6,934 replay frames and 48 checkpoints matched after excluding elapsed frame time and peak process memory. [Rebuilt G35 replay checks](g35-rebuild-replays.csv)

The rebuilt G35 High monsoon replay hit 54.39 and 57.14 ms at the same gate frame in the first run and repeat. Peak process memory rose by about 300 MiB across the surrounding transition in both runs. The cluster of six corner stalls from the first run did not recur. The separate CSV run recorded four drive stalls with aligned render-thread samples of 50.53–81.16 ms, GPU samples of 25.50–50.15 ms, and zero road-mesh build time on those samples. The observations locate the slow frames and leave the gate pause and intermittent outdoor stalls without a confirmed cause. [Rebuilt G35 stalls](g35-rebuild-stalls.csv)

The G35 comparison filters the first Road 5 runs to measured frames whose shared trace fields match exactly. That includes the camera, weather, traffic and character counts. The 16 walking and driving comparisons cover every measured drive frame and 401–609 measured walking frames per run. High monsoon p95 on those frames was 23.39 → 19.76 ms on foot and 23.45 → 19.60 ms in the sedan. These historical runs used different background load and the older runner requested checkpoint images. The results describe the recorded runs. [Matched G35 Road 5 intervals](g35-road5.csv)

The eight-second High monsoon driving comparison uses replay frames 974–1133. The camera, clock, rain, traffic and submitted character counts match throughout the clip. G35 is on the left and G47 is on the right. [Play the comparison](road5-high-rain.mp4) · [Frame range and package hashes](road5-high-rain.json)

On the 16 GiB Apple M4, the 16 standard G47 runs and two loaded High monsoon runs met every budget. The highest standard peak was 4,003 MiB. The first loaded run peaked at 3,994 MiB and its repeat at 3,983 MiB. Loaded High monsoon route p95 was 24.63 and 24.57 ms. Drive p95 was 25.72 and 24.92 ms. None of these 18 runs recorded a frame over 50 ms. The two standard series matched all 26,056 replay steps and 192 checkpoints from G46 after excluding timing and memory. [Release intervals and memory](performance.csv) · [Replay comparisons](replay.csv)

Fresh recaptures of the G46 package at roughly 35% estimated background CPU recorded a 54.45 ms gate frame in the first loaded run and zero frames over 50 ms in the repeat. Its original loaded runs recorded 17 and 35 at roughly 47% and 51% estimated background CPU. G47’s matched load replays did not reproduce the original long pauses. The host differences and screenshot readback across these series limit comparisons. [Retained spikes](stalls.csv) · [Original G46 measurements](../g46/README.md#packaged-performance)

In the two separate loaded CSV runs, the gate had the highest render-thread p95 at 31.31 and 32.32 ms. Driving built eight measured road meshes per run. On the frames that built a tile, road-mesh preparation p95 was 0.38 and 0.41 ms. Walking and driving stayed below 50 ms in both captures. The second run recorded 58.74 ms at shutdown as the CSV capture ended. The frame fell outside the aligned engine sample window, so it has no per-pass attribution. Peak process memory was 3,928 and 4,001 MiB. [Engine timing by leg](diagnostic.csv)

The final package passed M4 daylight and High monsoon replays. Two extra High monsoon runs with four compression workers raised estimated background CPU to about 44%. Both met budget. The first reached 4,013 MiB, leaving 83 MiB of headroom. The second recorded one 50.23 ms apartment frame, while both had zero frames over 50 ms on foot outside or while driving. The original G46 outdoor stalls remain unresolved. [Final-package stress intervals](performance.csv) · [Retained spikes](stalls.csv)

The Mac Development Game and Editor linked incrementally. Both isolated game bundles passed strict signature verification. The city archive and every cooked package container matched G46 byte-for-byte. The first build ran the release matrix. The later build added the opt-in frustum counts and ran the final pilot and visual passes. Both builds are identified by executable hash. Raw logs, engine CSVs, screenshots and package stages are in `Unreal/Saved/G47`. [Verified package hashes](builds.json)

All 86 Python tests passed. The current native build passed Banasree, Day, Native, StreetLife, ShopActivity and Traffic. The citywide check covered 201 spawns, 450 apartment entrances and 600 approaches to 300 Local guide storefronts. Daylight and monsoon ordinary-day trips returned home and reloaded, and the Johnson Road round trip passed on both shoulders in both conditions.
