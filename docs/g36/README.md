# Banasree · Finding the gate

[Roadmap](../../ROADMAP.md#graphics-roadmap) · [Repeat the captures](../../Unreal/README.md#g36-apartment-entrances) · [Lot decisions](lots.csv) · [Camera records](cameras.csv)

Start in **Banasree building 1** and go downstairs. Step outside and turn around. The ramp leads to a recessed steel gate with teal and cream tiles. The screened stair is to the west. Walk east past the pots behind a grille and cross to the striped canopy at Shital Tea House. Pack a milk tea, drive the 200 m route and try to find the gate again in rain.

[![Turn back toward the apartment gate and the narrow shop beside it](turn.jpg)](turn.jpg)

## Read the street without the signs

The original G35 walk shows [the approach to tea](g35-out.jpg) and [the return past the flower shop](g35-back.jpg). In the return view the shop sign was the clearest landmark for home.

These matched views use the High profile at 08:00. The first column switches off the apartment treatment in the G36 build. The third keeps the new geometry and suppresses lettering. Open any view to inspect it at full size.

| Original frontage | G36 | Lettering hidden |
| --- | --- | --- |
| [![West side before](01-original.jpg)](01-original.jpg) | [![Screened stair](01-entrances.jpg)](01-entrances.jpg) | [![Stair without lettering](01-unlettered.jpg)](01-unlettered.jpg) |
| [![Home before](02-original.jpg)](02-original.jpg) | [![Tiled gate at home](02-entrances.jpg)](02-entrances.jpg) | [![Gate without lettering](02-unlettered.jpg)](02-unlettered.jpg) |
| [![Eastern wall before](03-original.jpg)](03-original.jpg) | [![Pots inside a grille](03-entrances.jpg)](03-entrances.jpg) | [![Grille without lettering](03-unlettered.jpg)](03-unlettered.jpg) |

The shop stays on its original face. On corner lots the apartment entrance can turn towards the adjoining road. The upper floors keep their existing families and setbacks. A position seed selects the enclosed bay and the washing line. No new object occupies the walking strip.

| Looking east | Looking back | Shital Tea House |
| --- | --- | --- |
| [![Road 5 approach](04-unlettered.jpg)](04-unlettered.jpg) | [![Road 5 return](05-unlettered.jpg)](05-unlettered.jpg) | [![Tea counter and striped canopy](06-unlettered.jpg)](06-unlettered.jpg) |

## Road 7 without hand placement

The same street rules select the entrances on this second block. None of these lots has an entrance override. Road 5 has a tall indigo screen beside the tiled gate. Road 7 has longer runs of pale wall between entrances. Trees partly obscure the upper floors along the block.

| West | East | Along the block |
| --- | --- | --- |
| [![Road 7 west](07-unlettered.jpg)](07-unlettered.jpg) | [![Road 7 east](08-unlettered.jpg)](08-unlettered.jpg) | [![Road 7 block](09-unlettered.jpg)](09-unlettered.jpg) |

## What the tests establish

- The [lot ledger](lots.csv) records all 1,286 Banasree buildings. Of the 520 new entrances, four are pinned. A fifth override preserves the full tea counter. The 150 district site hashes still match the G35 bake. The gates reuse the original collision footprints, shop IDs, approach distances and save data.
- The ledger identifies the road segment by its endpoints. A blank street name can still have a mapped segment. The 183 lots with empty endpoints have no qualifying road within 35 m and use district defaults. Their gates face the existing shop side.
- The new replay walks farther along the residential pavement than G1. It uses the normal jog control briefly after leaving the tea house to reach the sedan in the original daylight traffic window. During testing, other arrival times left the car stuck in traffic. The underlying driving rules are unchanged.
- The [packaged runs](checkpoints.csv) compare prompts on and off in both weather conditions. The replay checks that the tea purchase deducts Tk 20 and removes one drink from stock, then parks and enters the original home. The [package record](builds.json) identifies the original and updated builds.

| Gate prompt | Buying tea | Walking home in rain |
| --- | --- | --- |
| [![Gate prompt](gate-hud.jpg)](gate-hud.jpg) | [![Counter after purchase](counter-hud.jpg)](counter-hud.jpg) | [![Return from the sedan](return.jpg)](return.jpg) |

**Player review remains open.** Show the unlettered views first. Can players distinguish the two blocks, identify the tea corner, then find their own entrance on foot? In the [rain view at home](rain-gate.jpg), umbrellas obscure part of the gate while the teal lintel stays visible. Record wrong turns and any obstruction by pedestrians, trees or umbrellas. The streets are original game locations informed by observations of Dhaka.

## Packaged performance

The Mac Development build uses a rebuilt executable and city archive with the existing cooked Unreal assets. The [package hashes](builds.json) show which files changed. The timing runs use the standard G1 shoulder route at 1440 × 900 on the 16 GiB M4. The gate walk and the fixed views above were captured separately.

All 13,028 steps matched the [G35 runs](../g35/performance.csv) on every logged field except timing and memory. Seven of eight standard runs met the [profile budgets](../banasree.md#provisional-budgets-for-the-next-graphics-pass). The M4 night drive exceeded its 33.33 ms limit. Standard runs peaked at 3,862 MiB on M4 and 3,961 MiB on High, below the 4,096 MiB cap.

**Walking / driving p95 in milliseconds**

| Profile | Day | Sunset | Night | Monsoon |
| --- | ---: | ---: | ---: | ---: |
| M4 · 75% | 24.57 / 21.94 | 30.72 / 30.49 | 34.34 / 39.62 | 31.07 / 27.67 |
| High · 100% | 44.97 / 28.71 | 45.56 / 38.33 | 42.95 / 41.47 | 45.75 / 36.01 |

The [walking and driving measurements](performance.csv) include counts above 16.67, 33.33 and 50 ms. Frame times were higher than in G35. Estimated background CPU use ranged from 39% to 56% during these standard runs, compared with 5% to 7% in G35 daylight. That difference limits what we can attribute to the new geometry. High entered reduced effects three times per standard run. M4 uses reduced effects throughout.

**High monsoon with three CPU workers**. All ten timing launches succeeded on the first attempt. Under sustained load the second run exceeded the 50 ms p95 limit for the route and drive. On foot, both runs had frequent stalls near the car and on the way home. Neither run sustained 30 fps.

| Run | Walk / drive p95 (ms) | Route p95 (ms) | Route frames over 50 ms | Peak MiB | Reduced effects intervals |
| --- | ---: | ---: | ---: | ---: | ---: |
| First | 53.05 / 47.15 | 49.66 | 86 | 4,037 | 4 |
| Second | 61.65 / 55.96 | 55.19 | 113 | 3,953 | 3 |
