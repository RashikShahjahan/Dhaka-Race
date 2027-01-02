# G46 · Test the street rules together

[Open the lettering-hidden player review](review.html) · [Reproduce the packaged checks](../../Unreal/README.md#g46-street-pilots)

Start from a residential gate and follow the change in the ground floors. On Johnson Road, look into Shankhari Bazar and back towards the crossing. The comparison views use the existing streets and traffic. The G46 capture switches to a wholesale inset on one Karwan Bazar building for the review. Its office entrance stays in use. Both versions are available at the same camera.

## Comparisons

| Set | Views | What to look for |
| --- | --- | --- |
| A | Banasree Road 5 and Shital Tea House | A run of gates, stairs and balconies gives way to a deep striped canopy where people gather. |
| B | Johnson Road, the turn, the lane and the return | The crossing and long sightline give way to closely spaced shutters and overhanging bays. Look back for the crossing lights. |
| C | Mirpur 10 junction and Mirpur 11 lane | An elevated deck and moving traffic give the junction a long axis. Lower homes and shorter walking lines frame the lane. |
| D | New Market and Karwan Bazar | Compare the retail awnings and walking crowd with a quieter pavement and cartons in a recessed bay. The two daylight scenes use the same lunchtime clock. |
| E | Motijheel front and back | Compare the glazed public lobby with the low openings and wall fittings around the corner. Look up to see how much of the office block still helps you orient. |
| F | Aftabnagar occupied frontage and open plot | Compare an active street face with a gap between the buildings. Check what the opening does to the sightline at walking height. |
| G | Gulshan and Hatirjheel | These are comparison scenes. Look for a broad office avenue and the open waterfront with its rail. |

All seven sets appear on High and M4 in daylight and monsoon. The review shuffles the sets and keeps the order of views within each set. The game HUD, building lettering, printed shop inserts and live bus destination boards are suppressed in the review captures. Sign frames, awnings, shutters, vehicles, traffic lights and pedestrians still provide visual clues.

### Technical visual review

The [first High views](first-cameras.csv) pointed away from the Mirpur viaduct and put the Motijheel back and Aftabnagar occupied lenses against walls. Compare the [first Mirpur junction](first/07.jpg) with the [view under the deck](high-day/07.jpg), and the [first Motijheel back](first/12.jpg) with the [service-lane view](high-day/12.jpg). The plot search also encountered a water-dominated view and foliage across the lens. The [final Aftabnagar opening](high-day/14.jpg) looks across bare ground with palms and a shallow wet edge towards the apartment skyline.

The New Market lens moved out from behind a wall and the two market views moved to lunchtime. Compare [New Market](high-day/09.jpg) with [Karwan Bazar](high-day/10.jpg). The Karwan Bazar pilot swaps one existing inset to the G42 wholesale artwork using its original placement and depth. The [original inset](controls/original-10.jpg) is available at the same camera. The [lettered tea corner](controls/lettering-02.jpg) and [lettered Mirpur junction](controls/lettering-07.jpg) show the mask controls.

The [camera records](cameras.csv) give the map areas, poses, clock, rain, traffic and submitted character draws. A submitted draw may sit outside the visible image. The 64 final views match camera poses across profiles and weather. Both High controls match the final daylight camera, clock and traffic records. The New Market scene tests browsing and retail frontage. The Karwan Bazar scene tests the physical loading cue through the existing street activity. A freight handoff, the Motijheel tower cue from farther down the back lane, and the real-world prevalence of the street uses still need review.

## Dhaka player review

**Optional player protocol.** [G59](../g59/comparison.md) evaluated the seven pilot sets using visual references and checked the routes automatically. Human recognition and navigation remain untested.

Show the seven unlabelled sets before sharing the answer key above. For each turn, ask what changes, what the ground floors are used for, what people are doing, and what stays visible in the skyline. Ask which area it resembles after the participant describes the street use. Accept unsure, ask which details informed the answer, and record any readable giveaway.

For the playable check, start at the Banasree flat. Ask the participant to look back at their gate, find Shital, buy tea, and return after driving. Repeat in rain. At Johnson Road, ask them to take the shopping-lane turn, walk to the far end of the pilot block, turn around and find the approach again. Record hints, missed turns, lost prompts and how long umbrellas obscure signs or faces. Keep the observations by weather, profile, direction and participant familiarity with the areas. Review repeat confusions before promoting a treatment.

The review page downloads the scene order and responses as a local JSON file. The instructions and answer key can be used in person. A scripted route and an inspection of captures can verify geometry, presentation and interaction. Player recognition and wayfinding require player feedback.

## Automated routes and builds

The native Old Dhaka check covers the Johnson Road approach, crossing, lane and return with normal walk and turn inputs and live traffic. All four daylight and monsoon runs on the two shoulders covered 153–154 m. The first route attempts stalled on straight waypoint lines. The final route approaches from the west side and takes the centre of the crossing into the lane. The retained first logs distinguish that path correction from an engine change.

The Banasree gate route used both profiles with the HUD off and on. It left the flat, checked the gate, passed a neighbour, bought tea for Tk 20, drove and parked, and returned home. The HUD pairs matched after excluding frame time and process peak memory. The [route records](routes.csv) include repeats on the final package. See the [daylight gate on return](controls/gate-turn.jpg) and the [monsoon tea exchange](controls/gate-handoff.jpg).

The baseline is G45 at `7eac8b575416464d98b6cbddea8d75a592c6545c`. The Mac Development Game and Editor linked incrementally. A wider Unreal rebuild was stopped before it could consume the disk reserve. The narrower compile and link used Unreal’s response files, and both staged applications passed strict signature verification. The [build records](builds.json) show the same city archive and cooked containers as G45. The workflow reused the cooked package and used byte-checked compression of some build objects to retain the existing captures, data and cache contents.

All 85 Python tests and the native Banasree suite passed. The ordinary-day check completed dry and wet trips and reloaded the saves. The prior native street-life, shop and traffic executables ran against the verified city archive. [Native travel](travel.csv) and [cast traces](cast.csv) matched G45. Raw visual passes, route logs and timings are under `Unreal/Saved/G46`.

## Packaged performance

The standard Road 5 shoulder replay runs outside the pilot capture. The 16 GiB Apple M4 used 1440 × 900, with scene resolution at 75% on M4 and 100% on High. Timing ran separately from the scene captures. All **13,028 first-run steps and 96 checkpoints** matched G45 after excluding frame time and peak process memory. Every repeat matched the corresponding G45 trace under the same exclusions. [Replay comparison](replay.csv)

All **18 runs met the route median, route and drive p95, and peak memory budgets**. The eight first runs recorded 38 measured frames over 50 ms. The eight standard repeats recorded 20. The two loaded High monsoon runs recorded 17 and 35. The highest peak was **4,081 MiB** on a standard High monsoon repeat, leaving **15 MiB** against the 4,096 MiB limit. [Budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass) · [G46 timings](performance.csv) · [Slow frames by leg](stalls.csv)

| High monsoon run | G45 → G46 route p95 ms | G45 → G46 drive p95 ms | G45 → G46 frames over 50 ms | G45 → G46 peak MiB |
| --- | ---: | ---: | ---: | ---: |
| First | 20.66 → 25.50 | 20.78 → 29.09 | 0 → 9 | 3,978 → 4,019 |
| Standard repeat | 21.33 → 24.08 | 21.44 → 24.51 | 0 → 2 | 3,970 → 4,081 |
| Loaded 1 | 25.00 → 31.27 | 26.30 → 27.72 | 0 → 17 | 4,057 → 3,976 |
| Loaded 2 | 23.75 → 35.56 | 24.19 → 42.56 | 0 → 35 | 4,007 → 3,839 |

The first loaded run reached **123.12 ms** on the way to the tea counter. The second reached **137.66 ms** at the counter and **118.54 ms** on the drive, with 18 driving frames over 50 ms. Both used three background compression workers. Estimated background CPU was 46.86% and 50.58%, compared with 32.61% and 32.69% in G45. The first standard High sunset run also reached 154.84 ms. These are observations on this Mac. The run budgets passed and intermittent stalls remain open. [G45 timing records](../g45/performance.csv)
