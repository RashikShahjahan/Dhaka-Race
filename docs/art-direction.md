# Dhaka Life art direction

![Tea stall concept with a scalloped canopy, a flowered cup and a painted rickshaw](tea-stall-concept.png)

*Concept art for [the graphics roadmap](../ROADMAP.md#graphics-roadmap). G1 established the palette and shop canopies. G2 brings in softer light and painted surfaces. G3 will change character shapes.*

## What the player should notice

From the other side of the road, the canopy should tell you where to get tea. At the counter, the seller’s smile and the cup should draw your eye. At arm’s length, a painted flower on the cup can echo a rickshaw panel outside. Keep the area behind the hands and faces quiet.

| Distance | Shape and colour |
| --- | --- |
| Across a street | Group balconies, trees and parked vehicles into clear silhouettes. Use peach, mint, butter or sky for broad walls. Give each building one contrasting trim colour. |
| At a shop | Repeat the canopy stripes in the phone guide. Keep the gold scalloped edge above heads. Let Bangla signs, grilles, hanging laundry and rooftop tanks distinguish the street. |
| In conversation | Start adult studies at four heads tall. Group hair into curved locks. Use broad brows, a small highlight in each eye and a readable smile. Vary face shape, skin tone, age and build. |
| In hand | Round the rims of a cup, a kettle and a biscuit jar enough to catch a highlight. Keep saucer and handle shapes distinct at the shoulder camera distance. |

## How to use the palette

[Swatches.inl](../Unreal/Source/DhakaLife/Swatches.inl) contains the shared sRGB values. Give strong colours small, deliberate jobs. Mango marks a selection, a stitched edge or a painted detail. Bottle green anchors a shopfront and a phone button. Ink on cream keeps small type readable. Keep skin tones independent of the clothing palette.

| Asset | Where to edit | What stays fixed |
| --- | --- | --- |
| Apartments and shops | [FINISHES](../Unreal/buildings.py) and [ground-floor paint](../Unreal/models.py) | Blender source swatches, window coordinates, sign artwork and doorway positions |
| Vehicles | [LIVERIES](../Unreal/models.py) | Body paint uses finish 245. Keep glazing, wheels, lamps and upholstery separate. |
| Clothing | [Resident fabrics](../Unreal/bake.py) and [wardrobe dyes](../Unreal/Source/DhakaLife/Animation.cpp) | Keep the saved dye indices and the original outfit option. |
| Canopies and guide | [Street profiles](../Unreal/Source/DhakaLife/Streetscape.cpp) | The street and phone use the same cloth and stripe pair. |
| HUD and phone | [Canvas](../Unreal/Source/DhakaLife/HudCanvas.h) and [phone](../Unreal/Source/DhakaLife/Phone.cpp) | Keep text, icons and labels legible alongside colour cues. |

## Shapes and surfaces for the next passes

- Use small bevels on corners that catch light. Give awnings, planters and vehicle roofs bigger curves that read from the pavement. Keep building footprints, wheel axles and seat anchors fixed.
- Aim for matte plaster and broad folds in cloth. Reserve sharp highlights for eyes, glass, glazed cups, brass and rainwater. Keep a soft contact shadow under shoes, wheels and table legs.
- Fit the new body to the existing standing height. Check an outfit in profile, sitting, reaching and climbing stairs. At the handoff, both faces and the saucer should fit between the player’s shoulder and the sign.

## G2 in the game

These are in-game captures from the High profile at 1440 × 900 on Mac. The people still use the original rigs.

| Daylight | Rain at night |
| --- | --- |
| [![A taxi approaches between painted storefronts and shaded pavements](soft-light-day.png)](soft-light-day.png) | [![Light from the shops reflects on a wet street at night](soft-light-rain.png)](soft-light-rain.png) |
| Look for a soft shadow under each pair of feet and a clear edge between the road and the kerb. | Check that you can see the shop entrance below the sign and follow the pavement past the dark courtyard. |

## Checking a change

For lighting and material changes, capture the same two routes before and after rebuilding. Copy the first set of images elsewhere before repeating the runs.

```sh
./Unreal/Play.command -DhakaLightingSmoke -DhakaProfile=High -RenderOffscreen -unattended -nosound
./Unreal/Play.command -DhakaG1=day -DhakaShoulders -DhakaProfile=High -RenderOffscreen -unattended -nosound
```

In `Unreal/Saved`, compare the [ten lighting views](../Unreal/README.md#citywide-rendering) for shadows under wheels, lit windows at dusk and reflections on wet roads. In `G1`, check the outfit against the apartment wall, the gate in shade and both faces at the tea counter. Repeat the street walk with `-DhakaG1=rain -DhakaProfile=M4` to check how wet surfaces read without the mirrored street view.

After editing the shared swatches, run `./Unreal/build-mac.sh` from the repository root. This updates the baked city and recompiles the C++ colours. A standalone app needs a new package. For a quick [Local guide replay](../Unreal/README.md#build-and-test), run the following command.

```sh
./Unreal/Play.command -DhakaCreatorSmoke -DhakaLocalGuide -RenderOffscreen -unattended -nosound -DhakaProfile=M4
```

Compare the guide, Banasree, Rampura and Old Dhaka in `Unreal/Saved/LocalGuide-*.png`. Look at the stripe pair, the edge of the canopy and the lettering in shade. Repeat the [citywide checks](../ROADMAP.md#visual-playtest) when changing shared assets.
