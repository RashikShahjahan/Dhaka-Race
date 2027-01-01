# G51 · Western compounds

[Compare the streets](index.html) · [Site counts](districts.csv) · [Repeat the checks](../../Unreal/README.md#g51-western-compounds)

**295 residential entrances in Dhanmondi and 74 tea shops in Mohammadpur change in play.** The other ten districts keep their G50 streets. In the gallery, the right panel opens on the playable street where available and a labelled proposal elsewhere. Choose *Release* to see what players will encounter.

| Dhanmondi · In play | Mohammadpur · In play | Bosila · Study only |
| --- | --- | --- |
| [![Planting behind the boundary wall](M4-day/01.jpg)](index.html#1) | [![Corner tea shop below homes](M4-day/03.jpg)](index.html#3) | [![Produce beneath unfinished concrete](M4-study/07.jpg)](index.html#7) |

The views cut between separate sites. Follow the coping and grille along [the lane](index.html#2). At [the corner](index.html#3) a painted band turns onto the side street. Look past the benches to the counter, then compare the space beneath [the exposed slab](index.html#6).

## District register

The search on 1 January 2027 UTC checked up to 50 Wikimedia Commons files within 700 m of each approximate centre, plus name searches for the first three districts. One spelling of Basila returned a busy search error. The Adabar search and route selection followed the art freeze. A nearby result can belong to another neighbourhood. The dates below come from the file records. Linked photographs are CC BY-SA 4.0 unless marked otherwise. Metadata leads were used only to identify gaps.

The 2023 and 2025 Street View observations were for orientation only. No reference image, traced geometry, lettering, face or video entered the game. Street layouts use the existing map data © OpenStreetMap contributors, ODbL 1.0. Districts follow the nearest game centre. Counts describe fitted game buildings and give no estimate of actual prevalence.

### Reviewed for play

| District | Evidence and decision |
| --- | --- |
| [Dhanmondi](index.html#1) | The 2025 orientation recorded planted walls and gaps between sellers. [East walkway](https://commons.wikimedia.org/?curid=193967022), BeardoSWAT, 25 April 2026, shows planting above a long masonry base and green grille. [Road 32](https://commons.wikimedia.org/?curid=178720283), SAKIB HOWLADER, 17 November 2025, shows deep tree shade. Use those edge details on existing residential lots along narrower undivided streets. The lake path cannot establish a standard residential wall height. Leave parked vehicles and cart positions alone. |
| [Mohammadpur](index.html#3) | The 2023 Tajmahal Road orientation located a shop corner below homes. [Tea stall](https://commons.wikimedia.org/?curid=114585415), 4 January 2022, and [restaurant frontage](https://commons.wikimedia.org/?curid=114585413), 3 January 2022, both Dead.rabbit, show open, brightly lit trading bays with strong horizontal sign bands. Apply the band and recessed seating only to existing tea shops near actual junctions. Bench spacing, colours and lamps are design choices. Check later changes to the shops and seating locally. |

### Awaiting evidence

All ten proposals below are confined to the G51 study. Keep the prior street in normal play until the local use, spacing and approach are verified.

| District | Proposal and remaining question |
| --- | --- |
| [Bosila](index.html#6) | The 2023 orientation suggested produce under an unfinished floor. [Elevated view](https://commons.wikimedia.org/?curid=121762692), Asivechowdhury, 13 August 2022, and [river view](https://commons.wikimedia.org/?curid=193967015), BeardoSWAT, 20 April 2026, show building mass and gaps. Neither establishes the current ground-floor use. Test a seller and separate trays under 11 existing unfinished markets. Verify construction, occupation and shoulder surface on foot. |
| [Kalabagan](index.html#9) | [Street Story 135](https://commons.wikimedia.org/?curid=162733131), Frameofashik, 1 October 2023, looks upward between buildings. Check if flower shops open onto the return frontage before using the wraparound band. |
| [Lalmatia](index.html#10) | [School metadata](https://commons.wikimedia.org/?curid=126359639), 6 November 2022, names Mohammadpur. Check private residential boundaries and the interruption at the lobby. |
| [Asad Gate](index.html#11) | [Memorial](https://commons.wikimedia.org/?curid=155357228), Ahp101, 19 November 2024, CC0, gives no reliable shop depth. Check the florist frontage and side approach. |
| [Shankar](index.html#12) | [Memorial metadata](https://commons.wikimedia.org/?curid=124753149), 19 October 2022, concerns a different use. Check how often planted walls interrupt the retail row. |
| [Rayer Bazar](index.html#13) | [Chand Uddyan](https://commons.wikimedia.org/?curid=144856749), SMA, 29 January 2024, CC0, is an elevated view. Confirm the ground-level counter and seating. |
| [Hazaribagh](index.html#14) | [Canal project metadata](https://commons.wikimedia.org/?curid=99001760), 12 January 2021, is historical. Two tea shops qualify for the study near link ends. Check the actual street turns and workshop mix. |
| [Dhaka Uddyan](index.html#15) | Twelve nearby results included [animal photography](https://commons.wikimedia.org/?curid=144668998), 28 January 2024, CC0, metadata only. Check covered retail depth and gaps along the quieter street. |
| [Ghatarchar](index.html#16) | The only nearby result was [river metadata](https://commons.wikimedia.org/?curid=140959249), 21 June 2023. Confirm whether exposed frames have occupied ground floors. Check approaches before extending any trading treatment. |
| [Adabar](index.html#17) | 23 nearby records. [Bookshop metadata](https://commons.wikimedia.org/?curid=146427696), 13 May 2023, concerns books. [Tower metadata](https://commons.wikimedia.org/?curid=173044470), 18 August 2025, names Shyamoli. Neither supports a produce seller beneath an open slab on the held-back route. |

## Fitting and tuning

The [western pass](../../Unreal/Source/DhakaLife/Western.h) selects existing buildings with a road facing the entrance. It excludes guide storefronts, fitted gates, market houses and minarets. The [renderer](../../Unreal/Source/DhakaLife/World.cpp) sets the original ground floor inside a new shell. The centre of the entrance, shop identity, upper floors, weather, fixed obstacles and navigation stay in place. Each shell takes the place of generic district displays. The G51-off control disables the two rendering layers in the same binary.

- **Gardens.** A brick base and plaster wall turn around each side of the compound. Slender bars show different heights of foliage. The lobby interrupts the centre. Only residential models 11–13 qualify.
- **Trading corners.** The [first pass](first/05.jpg) put bands on 98 Mohammadpur shops within 24 map metres of a link end. Some ends were bends. The [second pass](tune/05.jpg) requires the junction setback from a node with at least three arms for playable shops. This leaves 74. The study also tests link ends and florists in the other districts. The benches and lamps are scenery.
- **Open slab.** This study requires an existing unfinished Natun Bazaar. A posed vendor stands behind produce inside the original footprint. There is no new job, prompt or transaction. The [first Bosila lens](first/06.jpg) was below ground. The [second pass](tune/06.jpg) raised the eye and showed the brick infill above the beam. A tree cut across the [second counter view](tune/07.jpg). The final angle looks toward the seller. The revision also lowered the trays and rounded the produce.
- A passerby obscured the [first Dhanmondi lane](first/02.jpg). The [next angle](tune/02.jpg) exposed a blank return. Extending the garden treatment down the side closed that gap. The first two studies used 16 views each. The mesh, fitting rules and those camera choices were frozen before selecting the Adabar link.

### Adabar holdout

[Approach](index.html#17) · [Turn](index.html#18) · [Return](index.html#19) · [Walk records](adabar.csv)

Start 19.5 map metres along link 4084, on paving 0.32 scene units beyond the road edge, between tea shop 348 and market 349. Walk forward, face the market for 40 steps and return for the same number of steps as the outward leg. Each step lasts 50 ms. Both shoulders reached 19.904 m in 100 steps dry and 20.056 m in 117 steps wet. The return error was zero dry and 1.92 cm wet. All 1,028 paired positions matched exactly with and without the study. Both runs stayed on paving. Only the study submitted the open slab at market 349.

### Clearance

The [native test](../../Unreal/Tests/Western.cpp) checks three detail levels and all eight combinations of the two layer switches and study flag. It verifies vertices against the existing footprints, the original named prompt at each address, residential and trading eligibility, the original first floor and unchanged site, gate and shop-house inventories. The study adds 411 planted walls, 2,140 trading bays and 93 occupied frames outside the two playable districts.

For each of the 3,013 addresses the test walks three map metres towards the prompt. If the endpoint misses by more than 10 cm it tries six offsets within the same prompt. [All 128 centre misses](approaches.csv) include the best error. All 369 playable addresses passed, seven with an offset. Twelve of the 2,644 proposals missed all seven samples, including Adabar 693, away from the held-back walk. The same samples missed with G51 off. Straight samples cannot establish that a shop is unreachable. Keep these sites out of play for this treatment and check wider approaches before promotion.

The first citywide native run failed at the generic district bay expectation. A fitted western shell replaces those displays. The updated assertion checks the selected shell, its material and the absence of duplicate displays. The successful run counted 125,182 generic fitted lots across 150 districts, 264,154 side displays clear of shutters and 17,454 pairs with distinct finishes.

The Banasree, Native, Day, StreetLife, ShopActivity, Traffic, EasternHomes, HistoricCore, Northwest and Skyline suites passed with shared optimised C++20 objects and warnings as errors. Checks included all 201 spawns, 450 apartment entrances, 600 approaches to 300 guide shops, both shoulders on Johnson Road, 50 skyline drives, dry and wet ordinary days with reloads, and solo saves. All 87 Python tests passed. The 42 capture tests passed again with the final camera list. A second Adabar run checked the study seller's position between the trays and the recessed market. Its walking and approach results were identical.

### Packaged comparison

Mac Development Game and Editor builds passed. An intermediate compile saw a truncated World.cpp during an edit and reported three missing braces. Rebuilding the complete file succeeded. Xcode reported device support and simulator version warnings. The Editor warned about a Fab dependency, and the game logged a CSV toolset registration warning.

The [build records](builds.json) compare the retained G50 stage with two tuning builds and the final package. The new stage used an APFS clone and a fresh ad hoc signature. Strict verification passed. The city and all five cooked files matched G50. Only new tuning executables were stored as compressed deltas against G50 after byte comparison. A disk guard stopped the High repeats before launch. Sharing identical blocks between new G51 binaries and checking their hashes recovered space. No previous build, capture or cache was cleared.

**One failed M4 study launch.** The first process on 1 January at 08:24:51 UTC exited with SIGSEGV after 0.617 s, before logging or drawing a frame. The macOS report shows a Core Animation transaction flush, allocation and a memory tracker exception. The cause remains unresolved. The [startup record](startup.csv) keeps this failure separate from frame timings. A fresh process completed the 19 views.

The [camera log](cameras.csv) includes both tuning studies, eight final passes and four High repeats at 1440 × 900. Each process used a fresh user directory with the HUD hidden and signs masked. No save appeared. Camera positions and forward vectors matched. Within each weather condition, minutes, rain and traffic also matched. The clock was 480 in daylight and 67,210 in monsoon.

The first High stills overlapped compilation. Reduced effects were active at 15 of 19 control views, 17 release views, all 19 study views and 17 rain views. After compilation, all four High repeats stayed at full effects and 100% resolution. The [gallery](index.html) retains both sets. M4 stayed at 75% with reduced effects throughout. Use its fixed settings or the High repeats for a matched comparison.

[Raw RGB differences](pixels.csv) count changed pixels before JPEG export. With M4 daylight settings, the five playable examples changed at 193,433–699,666 of 1,296,000 pixels each against G51 off. Elsewhere three views matched exactly and the rest differed at 2–1,559 pixels. Switching from release to study changed 265,018–1,290,941 pixels at each of the 14 proposal views. Small differences also appeared in three playable examples. Matching camera records alone do not imply identical renders.

At [the busy edge](index.html#5), the painted band remains visible past a rickshaw. A different rickshaw crosses in [rain](High-rain-repeat/05.jpg). On the [quiet return](index.html#8), the ground opens to the side of the slab. Those daylight views logged 160 and 13 active vehicles respectively. The simulation counts include off-screen vehicles and do not measure actual street traffic. In [Adabar](index.html#19), nearer pedestrians obscure part of the return. The [turn](index.html#18) is close to the shop. Neither camera was moved after inspection.

## Road 5 on the packaged Mac

**All 18 runs met the budgets. Every route p95 was slower than its G50 counterpart.** Each cell shows the first run / repeat. Timing used 1440 × 900 with no screenshot readback. The loaded pair added three CPU workers. The [full results](performance.csv) separate walking, driving and the entire route, including counts above 16.67, 33.33 and 50 ms.

| Run | Route median ms | Route p95 ms | Drive p95 ms | Peak MiB | Over 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| M4 day | 8.92 / 9.17 | 10.95 / 12.41 | 10.55 / 11.15 | 3858.1 / 3871.0 | 0 / 0 |
| M4 sunset | 10.6 / 10.5 | 12.72 / 12.0 | 13.06 / 12.09 | 3936.2 / 3949.9 | 0 / 0 |
| M4 night | 9.7 / 10.69 | 11.37 / 13.36 | 11.35 / 12.61 | 3916.7 / 3919.5 | 0 / 0 |
| M4 rain | 8.75 / 11.14 | 11.1 / 16.22 | 11.49 / 15.32 | 3899.7 / 3955.3 | 0 / 0 |
| High day | 13.92 / 14.3 | 15.84 / 16.19 | 15.9 / 15.23 | 3915.5 / 3916.7 | 0 / 0 |
| High sunset | 17.35 / 17.74 | 21.53 / 21.13 | 22.71 / 23.22 | 4064.8 / 3718.3 | 0 / 0 |
| High night | 15.32 / 17.46 | 17.61 / 20.13 | 18.52 / 21.04 | 3909.3 / 3909.0 | 0 / 0 |
| High rain | 14.59 / 15.97 | 21.04 / 23.8 | 21.21 / 23.89 | 3847.1 / 4086.2 | 0 / 0 |
| High rain loaded | 17.24 / 16.76 | 26.68 / 24.28 | 26.5 / 24.92 | 4013.8 / 3994.4 | 3 / 1 |

The [replay comparison](replay.csv) matched all 29,628 rows and all 216 checkpoints against G50 at `99be3eb8`, including position, camera and traffic. Only elapsed time and peak bytes were excluded. The [G35 comparison](g35-road5.csv) uses 7,254 of 9,412 measured walking and driving pairs from the first runs. Those pairs match on every shared state field. Different traffic and cameras limit the comparison with G35.

G50 and G51 each recorded zero standard intervals above 50 ms. Walking and driving p95 rose in both takes of every condition. The largest standard increases came in the M4 rain repeat, up 6.19 ms on foot and 4.82 ms driving. Estimated background CPU there rose from 6.31% to 14.73%. The High rain repeat peaked just 9.8 MiB below the 4,096 MiB limit. High reduced effects once in the first rain run and twice in the repeat.

**Loaded High rain stalled at apartment frame 267 on both takes.** The [first run](stalls.csv) took 56.81 ms there, 53.74 ms boarding at frame 832 and 50.24 ms on the return at 1534. The repeat reached 59.37 ms in the apartment. Neither drive stalled. G50 had no loaded stalls in its budget runs. Route p95 rose from 23.10 to 26.68 ms and from 23.16 to 24.28 ms. Estimated background CPU rose from 35.64% and 34.64% to 43.08% and 39.35%. G51 entered reduced effects three and five times.

### High rain diagnostics

Six additional runs used the same executable with both western layers off and on. Each matched the G50 first take for its load condition on all 1,786 replay rows and 12 checkpoints. These results are separate from the budget runs.

| Test | G51 | Background CPU | Peak MiB | Route p95 ms | Max ms | Over 50 ms | Reduced effects intervals |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Timing | Off | 7.98% | 4084.5 | 23.66 | 33.90 | 0 | 1 |
| Timing | On | 6.38% | 3969.6 | 23.27 | 31.58 | 0 | 1 |
| Engine profile | Off | 7.08% | 4087.9 | 23.18 | 43.57 | 0 | 1 |
| Engine profile | On | 5.79% | 4060.0 | 23.27 | 87.41 | 1 | 0 |
| Loaded engine profile | Off | 35.07% | 3746.4 | 24.32 | 55.31 | 2 | 6 |
| Loaded engine profile | On | 34.73% | 3951.4 | 24.37 | 82.16 | 1 | 6 |

All four [engine profiles](diagnostic.csv) aligned at a two-frame offset with median absolute errors of 0.030–0.047 ms. The [individual samples](rain-frames.csv) show that frame 267, still labelled apartment, is the cut outdoors. The camera moves to the street and the people count jumps from one to 115. The unloaded profiles took 30.78 ms off and 20.37 ms on at that cut.

Under load, the cut took **53.20 ms off and 47.07 ms on**. Game thread times were 52.25 and 46.35 ms. Geometry reads took 18.20 and 15.40 ms, with 10.42 and 10.48 ms drawing people. Neither sample recorded a tile build. The stall recurred with the western changes disabled. The profiles do not isolate a cause.

The other [aligned stall](diagnostic-stalls.csv) came with G51 off during the loaded drive. Frame 1005 took 55.31 ms with 47.84 ms on the render thread. GPU time reached 50.81 ms on the following sample. Neither sample recorded geometry reads or tile builds. With G51 on, both profiles stalled during shutdown at frame 1774, after engine sampling ended. The 87.41 ms and 82.16 ms intervals remain in the totals. Neither profile pair reproduced the boarding or return stalls. Background load, effects transitions and launch order varied. The peak memory differences cannot be assigned to the western layers alone.

### Western street timings

The [64 stationary windows](regional.csv) cover frames 13–32 of each of the first eight 36-frame holds. Each process visited all 19 cameras without reading back images. Values show p95 in ms with **G51 off → on**. The second pair reversed the launch order. M4 stayed on reduced effects and High kept full effects in every window. No road tiles were built in these windows. The CSV lists tile and geometry costs during camera cuts separately.

| View | M4 first | M4 repeat | High first | High repeat |
| --- | ---: | ---: | ---: | ---: |
| Dhanmondi wall | 8.6 → 9.26 | 8.66 → 9.0 | 13.43 → 13.56 | 13.36 → 13.72 |
| Dhanmondi lane | 9.21 → 9.35 | 9.18 → 9.1 | 12.14 → 12.32 | 12.23 → 12.4 |
| Mohammadpur corner | 8.45 → 8.62 | 8.67 → 8.52 | 12.19 → 12.06 | 12.25 → 12.75 |
| Mohammadpur counter | 9.14 → 9.18 | 9.09 → 9.36 | 11.68 → 11.09 | 11.36 → 11.89 |
| Mohammadpur approach | 8.57 → 8.77 | 8.67 → 9.29 | 12.04 → 11.46 | 11.52 → 12.28 |
| Bosila frame | 8.91 → 8.98 | 8.96 → 8.88 | 11.82 → 10.52 | 10.91 → 11.98 |
| Bosila produce | 9.11 → 8.79 | 9.04 → 9.25 | 14.87 → 13.35 | 13.51 → 14.33 |
| Bosila return | 9.15 → 9.01 | 8.8 → 9.17 | 14.61 → 14.06 | 14.68 → 14.18 |

The Dhanmondi wall cost 0.34–0.66 ms more on M4 and 0.13–0.36 ms more on High. The busy Mohammadpur approach rose by 0.20 and 0.62 ms on M4. On High it fell by 0.58 ms then rose by 0.76 ms. The Bosila seller and slab were absent on both sides of the timing test, yet High at the produce view fell by 1.52 ms then rose by 0.82 ms. The largest interval in any window with G51 enabled was 14.58 ms. These short samples show local variation and cannot establish smooth travel between districts.

## Open review

Keep the ten study districts and the twelve approach exceptions on the list for local verification. Test the changes across district boundaries at G58. Dhaka player review remains at G59 alongside the [G46 pilot](../g46/README.md#dhaka-player-review) and [G47 comparison with rebuilt G35](../g47/README.md). Ask what happens behind each wall, where trade begins and whether the Adabar turn is readable from either direction without signs. No Dhaka player responses were collected in G51.
