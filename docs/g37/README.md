# Old Dhaka · Finding the turn

[Roadmap](../../ROADMAP.md#graphics-roadmap) · [Repeat the checks](../../Unreal/README.md#g37-old-dhaka) · [Lot decisions](lots.csv) · [Camera records](cameras.csv) · [Package hashes](builds.json)

Walk south on the west side of Johnson Road. Turn right at the crossing beside the jeweller. Look for cloth and a barber’s mirror on either side of a closed teal shutter. Opposite it, a plum folding gate separates the travel shop from the general store. Turn around. The red band above the shutters runs back to the lights at the crossing.

[![Looking east from the shopping lane towards the crossing, with shop lettering hidden](high-unlettered-06.jpg)](high-unlettered-06.jpg)

## Three streets without lettering

| Profile | Johnson Road | Shankhari Bazar lane | Banasree Road 5 |
| --- | --- | --- | --- |
| High | [![Open sky over the divided road](high-unlettered-01.jpg)](high-unlettered-01.jpg) | [![Two floors close over the counters](high-unlettered-03.jpg)](high-unlettered-03.jpg) | [![Planted residential gates](high-unlettered-08.jpg)](high-unlettered-08.jpg) |
| M4 | [![Approach on M4](m4-unlettered-01.jpg)](m4-unlettered-01.jpg) | [![Lane on M4](m4-unlettered-03.jpg)](m4-unlettered-03.jpg) | [![Road 5 on M4](m4-unlettered-08.jpg)](m4-unlettered-08.jpg) |

The approach has a long view down the median. Inside the lane the first storey steps in and out above short striped shades. The two sides have different grille patterns. On Road 5 there is space between the gates for planting and screened stairs.

**Player review is open.** Show the three unlabelled pictures in a different order to each player. Ask what each street is used for, where they think it is and what they recognised. Then try the turn with normal controls. Record missed turns, obstructions and “unsure” answers. The observations above come from inspecting the game captures.

## Both sides of the lane

The Original and G37 columns use the same 08:00 cameras with the shop lettering hidden. Original disables the new shop houses in the same package. It shows the earlier frontage, including the angled wall at the far end of the view. The lane bends past that wall. This pilot covers the segment between the wall and Johnson Road.

| View | Original | G37 | With signs |
| --- | --- | --- | --- |
| Approach | [Before](high-original-01.jpg) | [After](high-unlettered-01.jpg) | [Jeweller at the crossing](high-market-09.jpg) |
| At the turn | [![Original corner](high-original-02.jpg)](high-original-02.jpg) | [![Red band wrapping the corner](high-unlettered-02.jpg)](high-unlettered-02.jpg) | [Corner in rain](high-rain-02.jpg) |
| Looking west | [![Original continuous counters](high-original-03.jpg)](high-original-03.jpg) | [![Alternating gates and recessed displays](high-unlettered-03.jpg)](high-unlettered-03.jpg) | [![Two pairs of shop signs](high-market-03.jpg)](high-market-03.jpg) |
| North | [![Original awning](high-original-04.jpg)](high-original-04.jpg) | [![Closed shutter with washing above](high-unlettered-04.jpg)](high-unlettered-04.jpg) | [![Padma Textiles and the shutter](high-market-04.jpg)](high-market-04.jpg) |
| South | [![Original shop bays](high-original-05.jpg)](high-original-05.jpg) | [![Folding gate and window displays](high-unlettered-05.jpg)](high-unlettered-05.jpg) | [![The travel counter](high-market-05.jpg)](high-market-05.jpg) |
| Return | [Before](high-original-06.jpg) | [High](high-unlettered-06.jpg) · [M4](m4-unlettered-06.jpg) | [Back to Johnson Road](high-market-06.jpg) |

The [corner detail](high-unlettered-07.jpg) shows how the signal partly hides the end of the band. From farther back the band, shutters and opening onto the road are visible together. Compare the [rainy approach](high-rain-01.jpg), [lane](high-rain-03.jpg) and [return](high-rain-06.jpg).

## Shoulder checks

Press **C** at street zoom. These pairs keep the player in place and use the normal follow camera. Check the projecting boards, brackets and valances as well as the street beyond.

| Position | Left shoulder · High | Right shoulder · High | Monsoon pairs |
| --- | --- | --- | --- |
| Crossing | [![Left of the corner shop](high-unlettered-09.jpg)](high-unlettered-09.jpg) | [![Right of the corner shop](high-unlettered-10.jpg)](high-unlettered-10.jpg) | High [left](high-rain-09.jpg) / [right](high-rain-10.jpg) · M4 [left](m4-rain-09.jpg) / [right](m4-rain-10.jpg) |
| North shops | [![Facing the shutter](high-unlettered-11.jpg)](high-unlettered-11.jpg) | [![Beside the barber’s mirror](high-unlettered-12.jpg)](high-unlettered-12.jpg) | High [left](high-rain-11.jpg) / [right](high-rain-12.jpg) · M4 [left](m4-rain-11.jpg) / [right](m4-rain-12.jpg) |
| South shops | [![Along the folding gate](high-unlettered-13.jpg)](high-unlettered-13.jpg) | [![Under the edge of the general store shade](high-unlettered-14.jpg)](high-unlettered-14.jpg) | High [left](high-rain-13.jpg) / [right](high-rain-14.jpg) · M4 [left](m4-rain-13.jpg) / [right](m4-rain-14.jpg) |

No new fitting cut through the lens in these pairs. Umbrellas and the signal sometimes obscure part of a shop. These are checks at three standing positions. Continuous camera movement still needs player review.

## Scope and verification

- The game map has an unnamed westbound link from (1172, 9692) to (1115, 9693) in Shankhari Bazar. Coordinates are local metres east and south. The game street is an original interpretation. Map data © OpenStreetMap contributors, ODbL 1.0.
- Six buildings received the treatment. Two face the lane, three face the wider road and one turns the red band around the corner. Their two existing shop addresses stay open to interaction on either side of a separate shutter or folding gate. The closed bays are static. Shop hours, stock and prompts follow the existing simulation.
- All 81 Python tests passed. All 150 district site hashes matched G36. Only Shankhari Bazar’s building report changed. The new ground floors, signs, goods and first-storey rooms stay inside the original lot bounds. Road widths and pedestrian collision footprints are unchanged.
- Native tests checked all six buildings at three detail levels. The ordinary walking resolver traversed two paths around the turn in both directions with fixed obstacles. City checks covered 201 spawns, 450 apartment entrances and 600 approaches to 300 guide shops. Road 5 and the dry and wet full-day trips passed their save and reload checks.
- The Mac Development build used a rebuilt executable and city archive. The five cooked package files retained their G36 hashes. The combined build failed during local signing. Separate Xcode staging and packaging succeeded. After the final changes to sign brackets and shelves, both apps passed signature verification and matched the staged executable, city and cooked files.
- Each profile produced 14 views in four passes at 1440 × 900. The logged camera, clock, rain and traffic counts matched across the three daylight passes and between profiles for each pass. The rain pass runs at 16:10. The Road 5 view uses the [G36 camera](../g36/cameras.csv).

## Packaged Road 5 replay

These runs measure the usual Banasree trip on a 16 GB Apple M4 at 1440 × 900. They check for regressions elsewhere in the city. They do not measure frame rates in the shopping lane. All 13,028 steps across the eight standard runs matched [G35](../g35/performance.csv) on every logged field except frame time and peak memory.

All eight standard runs met the [profile budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass). Peak memory reached 3,917 MiB on M4 and 4,043 MiB on High against a 4,096 MiB cap. The table shows outdoor walking and driving p95 frame times in milliseconds.

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 · 75% | 14.59 / 12.67 | 21.12 / 14.06 | 12.46 / 12.09 | 12.87 / 14.50 |
| High · 100% | 16.54 / 15.43 | 20.40 / 23.05 | 24.62 / 19.59 | 25.05 / 24.47 |

The [measurements](performance.csv) include counts above 16.67, 33.33 and 50 ms. There were [20 frames above 50 ms](stalls.csv) across the eight routes. The longest took 217 ms on the High daylight return walk. High used reduced effects twice at night and twice in monsoon rain. M4 uses them throughout.

The M4 night drive cleared the limit it missed in [G36](../g36/performance.csv). Estimated background CPU use across the standard runs ranged from 7% to 24%, well below G36’s 39% to 56%. The difference in load limits any comparison of rendering costs.

### High monsoon with three CPU workers

| Run | Walk / drive p95 (ms) | Route p95 (ms) | Route frames over 50 ms | Peak MiB | Reduced effects intervals |
| --- | ---: | ---: | ---: | ---: | ---: |
| First | 26.11 / 23.73 | 24.12 | 3 | 4,002 | 5 |
| Second | 34.09 / 26.60 | 30.82 | 18 | 3,866 | 4 |

All ten timing launches succeeded on the first attempt. Both loaded runs matched the G35 rain replay and met the High budgets. Stalls persist. On the second run 14 of the 18 stalls occurred outdoors on foot, including a 147 ms frame at the gate. Estimated background CPU use rose from 37% to 48% between runs.
