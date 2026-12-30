# Dhaka Life model credits

## Maya and Rafi

The G3 cast uses [original geometry](Unreal/Source/DhakaLife/Cast.h) and [procedural surface colours](Unreal/Cast.ush), including the bodies, faces, hair, clothes and accessories. Animation uses the existing shared skeleton and motion clips.

The earlier G2 first outfits, available with `-DhakaG2Cast`, use two busts published by Mint under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

| Character | Model | Source triangles |
| --- | --- | ---: |
| Maya | [South Asian Woman Head](https://mint.gg/free-3d-models/south-asian-woman-head) | 18,946 |
| Rafi | [South Asian Man Head](https://mint.gg/free-3d-models/south-asian-man-head) | 19,266 |

The original GLBs are bundled in `Unreal/Data/Art/Mint`. Dhaka Life fits each head to a Studio body and binds it to the shared skeleton. The project keeps the original head geometry and uses the source textures for the hairline and ears. The game reshapes the profiles, adds sculpted hair and shades the skin, eyes, brows, lips and facial hair in the player material. The outfits and earrings come from the project.

## Atmosphere and sound

The [myna, tabby, sleeping dog and canna flowers](Unreal/atmosphere.py) are original procedural meshes. The krishnachura uses the existing [tree and flower atlas](Tools/Blender/botany.py). [Soundscape](Unreal/soundscape.py) synthesizes broom strokes, market crates and weighing pans, drain bubbles and frogs. The crowd bed retains its [existing credit](Unreal/Data/Foley/CREDITS.txt).

## Everyday street life

[streetlife.py](Unreal/streetlife.py) generates seven original meshes for the shared cast. The school bag includes the straps and tie. The other meshes are the office lanyard, guard’s cap, tea glass, wicket, bat and tennis ball. They use the project palette and the existing street mesh builder.

## Infrastructure and skyline

[skyline.py](Unreal/skyline.py) generates original metro cars, viaducts, flyovers, piers, footbridges, stairs, level crossings, minarets and waterfront arches. Their placement uses the road graph, water mask and mosque locations from the [bundled city data](ATTRIBUTION.txt).

## Blender street and café models

[Streets.blend](Tools/Blender/Streets.blend) contains seven original pavement and utility meshes. Their posters and shop signs reuse the Bangla artwork from [shopfronts.swift](Tools/shopfronts.swift). The [street mesh generator](Unreal/streetscape.py) adds original precast drain covers, grooved kerb ramps, twisted service cables and pole-mounted transformers.

[Buildings.blend](Tools/Blender/Buildings.blend) contains 40 original building modules and ten linked example assemblies. The ground floors reuse the shop artwork from the 16 street models in Data/City/Models. [The Blender guide](Tools/Blender/README.md) describes the source geometry and exports.

The [G13 shop generator](Unreal/shopfronts.py) builds original storefronts, corrugated awnings, shutters, counter panels and merchandise. [Trades.json](Unreal/Data/Art/Trades.json) supplies fictional Bangla shop names and taglines. [The artwork generator](Tools/shopfronts.swift) draws the borders, brush strokes and corner motifs and sets the lettering in Kohinoor Bangla Semibold. Only the rendered [sign atlas](Unreal/Data/Art/Shopfronts.png) ships with the game.

[Dhaka.blend](Tools/Blender/Dhaka.blend) and its [street and café GLBs](Unreal/Data/Art/Blender) include custom vehicle, façade, tea cart, table, apron and vegetation geometry. The [cycle rickshaw](Tools/Blender/rickshaws.py) and [CNG](Tools/Blender/transit.py) use original bodywork, wheels, floral panels and canopy patterns. The shopkeepers adapt the dressed Studio characters and their skin weights to the shared Unreal skeleton. Their aprons use the same rig. Shop signs reuse the project's Bangla lettering. The original character and prop sources are credited below.

[Vehicles.blend](Tools/Blender/Vehicles.blend) contains 35 export meshes. The taxi, sedan, van, SUV, delivery van and sport hatchback use original [lofted bodywork](Tools/Blender/fleet.py) fitted to the earlier Kenney Car Kit footprints. The [buses and motorcycle](Tools/Blender/coaches.py), helmeted rider, [seated occupants and lamps](Tools/Blender/occupants.py) and [river launch](Tools/Blender/launch.py) use original geometry fitted to the previous vehicles. The local plates and signs reuse [Transit.png](Unreal/Data/Art/Transit.png) from the supplied bus artwork and the project’s Bangla lettering.

### G23 vegetation

[Canopy](Tools/Blender/canopy.py) and [Botany](Tools/Blender/botany.py) generate the original trees, vines, verge plants, fallen flowers and [leaf atlas](Unreal/Data/Art/Canopy.tga). The planting mix draws on three Dhaka field surveys. Individual tree locations and proportions are artistic choices.

- [Dhanmondi, Hatirjheel and Gulshan lakesides](https://doi.org/10.3329/bjpt.v30i2.70502) informed the use of mahogany, mango, coconut, krishnachura, rain tree, banyan and tal.
- [Dhaka road dividers](https://www.banglajol.info/index.php/BJPT/article/view/54214) informed the compact bakul and columnar debdaru along avenues.
- The [Mirpur flora checklist](https://www.researchgate.net/publication/344962688_Checklist_of_Angiosperms_extant_in_Mirpur_area_of_Dhaka_city) records both deshi khejur and tal palms.

## G9 interface

[Interface.png](Unreal/Data/Art/Interface.png) contains 24 original illustrations and Bangla lettering. [The source](Tools/interface.swift) draws the icons with AppKit and sets the labels in Kohinoor Bangla Semibold on macOS. The game ships the rendered artwork. No font files are bundled with the atlas.

## G7 interiors and food

[Food.blend](Tools/Blender/Food.blend) contains 23 original vertex-painted models made with [food.py](Tools/Blender/food.py). The plates, bowls, drinks, grocery packs, takeaway box, cup and teapot use the project's palette and floral designs. [Dhaka.blend](Tools/Blender/Dhaka.blend) supplies five original [seating and table models](Tools/Blender/furniture.py). The [apartment](Unreal/Source/DhakaLife/Apartment.h) and [shop](Unreal/Source/DhakaLife/Interiors.cpp) fittings use original procedural geometry. Shop boards reuse the existing lettering.

## Poly Haven building details

The street renderer instances these [CC0](https://polyhaven.com/license) fittings on nearby buildings. They use the same embedded diffuse texture format as the interior props. Each mesh faces local −Z.

| Source | Placement | Triangles per instance |
| --- | --- | ---: |
| [Exterior Aircon Unit](https://polyhaven.com/a/exterior_aircon_unit) | Clean and weathered condenser variants | 1,891 |
| [Rollershutter Window 01](https://polyhaven.com/a/rollershutter_window_01) | Wide side windows | 552 |
| [Rollershutter Window 02](https://polyhaven.com/a/rollershutter_window_02) | Narrow side windows | 560 |
| [Rollershutter Door](https://polyhaven.com/a/rollershutter_door) | Side doors and mill loading bays | 552 |

## Poly Haven shop props

The [CC0](https://polyhaven.com/license) models in `Unreal/Data/Art/PolyHaven` are local GLBs with one embedded 1K diffuse JPEG each. The game uses their mesh normals and its own material finishes. No downloads are required to build or play.

| Source | Adaptation | Triangles per instance |
| --- | --- | ---: |
| [Plastic Monobloc Chair 01](https://polyhaven.com/a/plastic_monobloc_chair_01) | Floor pivot and seat height fitted to the sitting animation | 3,356 |
| [Tea Set 01](https://polyhaven.com/a/tea_set_01) | Small cup 01 with circular saucer 03 and an added milk tea surface | 1,302 |
| [Tea Set 01](https://polyhaven.com/a/tea_set_01) | Teapot 01 with its lid, sharing the cup texture | 2,500 |
| [Plastic Crate 01](https://polyhaven.com/a/plastic_crate_01) | Produce display with open lattice sides | 10,272 |
| [Food Apple 01](https://polyhaven.com/a/food_apple_01) | Front tray | 408 |
| [Lemon](https://polyhaven.com/a/lemon) | Three layers in each crate | 300 |
| [Food Lime 01](https://polyhaven.com/a/food_lime_01) | Back tray | 401 |
| [Potted Plant 04](https://polyhaven.com/a/potted_plant_04) | Counter and florist display | 3,484 |
| [Potted Plant 02](https://polyhaven.com/a/potted_plant_02) | Floor pot and foliage with a shared pivot | 11,051 |
| [Sofa 02](https://polyhaven.com/a/sofa_02) | Bank and salon seating | 2,728 |
| [Sofa 03](https://polyhaven.com/a/sofa_03) | Lobby seating | 5,300 |
| [Painted Wooden Sofa](https://polyhaven.com/a/painted_wooden_sofa) | Travel agency seating | 5,200 |
| [Jug 01](https://polyhaven.com/a/jug_01) | Café counter | 1,200 |
| [Brass Vase 02](https://polyhaven.com/a/brass_vase_02) | Jewellery and flower shops | 1,199 |
| [Ceramic Vase 01](https://polyhaven.com/a/ceramic_vase_01) | Flower shops and waiting rooms | 1,396 |

G7 replaced the Monobloc chair, tea set, both sofas and painted bench with the original models above. Their Poly Haven sources remain in the repository for reference. The tea set, crate and fruit were simplified with meshoptimizer 0.24.0 before export. Keep the GLB mesh names from `shop_props` in `Unreal/models.py` with transforms applied in metres. The baker selects each mesh by name and ignores scene transforms.

## Character and prop kits

The additional models packed into `Unreal/Data/City/art.bin` are from the following [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) collections. The app includes the credits in `Dhaka/ATTRIBUTION.txt` and loads everything locally.

* **Quaternius** contributed the source designs for the modular clothing, hair and backpack. See [Ultimate Modular Characters](https://quaternius.com/packs/ultimatemodularcharacters.html), [Ultimate Modular Women](https://quaternius.com/packs/ultimatemodularwomen.html), [Universal Base Characters](https://quaternius.com/packs/universalbasecharacters.html) and [Survival Pack](https://quaternius.com/packs/survival.html).
* **Kenney** created the [Car Kit](https://kenney.nl/assets/car-kit), [Food Kit](https://kenney.nl/assets/food-kit), [Furniture Kit](https://kenney.nl/assets/furniture-kit) and [Nature Kit](https://kenney.nl/assets/nature-kit). The packer flattens node transforms, normalizes dimensions, converts winding and bakes material colours into the vertices.

The game fits the modular clothing to its own skeleton and pairs it with locally modelled faces, saris, lungis, panjabis, salwar kameez and scarves. The 32 GLBs under `Unreal/Data/City/Models` come from the supplied game. See [the original credits](ATTRIBUTION.txt) for those sources and the other bundled content.

## Rebuilding the optional model pack

The checked-in pack is ready to use. To reproduce it, place the following GLBs under `build/kits`. The links pin the distribution revisions. Each filename in the table has a `.glb` suffix.

| Distribution and folder | File stems | Local names |
| --- | --- | --- |
| [Quaternius showcase](https://github.com/trebeljahr/quaternius-showcase/tree/e47a86cdc6a7c57ea8c8e515602953da2e24c50e/public/glb) `modular_men` | Casual, Casual2, Suit, Worker | Prefix with `modular_men` |
| Same distribution, `modular_women` | Casual, Suit, Worker | Prefix with `modular_women` |
| Same distribution, `survival_pack` | Backpack | survival_pack |
| [The Lost Storm](https://github.com/marginsystems/the-lost-storm/tree/0c05e8f05e033952a71254062aea55d0898d60ee/public/models/wear) | man/hair, woman/hair | man, woman |
| [TGE assets](https://github.com/Hidencod/tge-assets/tree/910146fb1a9e598f9eafd3bf0fa6ef8294d5f693/packs) `car-kit` | taxi, sedan, van, suv, hatchback-sports, delivery | Unchanged |
| Same distribution, `food-kit` | apple, banana, grapes, pineapple, pear, bowl, plate, cup-tea, pot-stew, bread, egg-cooked, watermelon, pumpkin, cabbage, eggplant, tomato | Unchanged |
| Same distribution, `furniture-kit` | pottedplant, plantsmall2, plantsmall3, chaircushion, chairdesk, laptop, books, kitchenblender, kitchencoffeemachine, bench | Unchanged |
| Same distribution, `nature-kit` | plant-bushdetailed, flower-redb, flower-yellowa | Unchanged |

With Python 3, NumPy, ImageMagick 7 and Node.js installed, run the following from the project root. Meshoptimizer decodes the compressed hairstyles during conversion.

```sh
npm install --prefix build/kits --ignore-scripts --no-audit --no-fund meshoptimizer@0.24.0
python3 Tools/pack_models.py build/kits
python3 Tools/check_data.py
```

The separate Bangla lettering atlas is rendered text. To regenerate it on macOS with Kohinoor Bangla, run `swift Tools/lettering.swift`.
