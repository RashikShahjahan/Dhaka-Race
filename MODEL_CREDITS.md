# Dhaka Life model credits

## Blender street and café models

[Streets.blend](Tools/Blender/Streets.blend) contains seven original pavement and utility meshes. Their posters and shop signs reuse the Bangla artwork from [shopfronts.swift](Tools/shopfronts.swift).

[Buildings.blend](Tools/Blender/Buildings.blend) contains 40 original building modules and ten linked example assemblies. The ground floors reuse the shop artwork from the 16 street models in Data/City/Models. [The Blender guide](Tools/Blender/README.md) describes the source geometry and exports.

[Dhaka.blend](Tools/Blender/Dhaka.blend) and its [21 street and café GLBs](Unreal/Data/Art/Blender) include custom vehicle, façade, tea cart, table, apron and vegetation geometry. The CNG and cycle rickshaw incorporate the project’s existing [transit parts](Tools/Blender/transit.py). The shopkeepers adapt the dressed Studio characters and their skin weights to the shared Unreal skeleton. Their aprons use the same rig. Shop signs reuse the project's Bangla lettering. The original character and prop sources are credited below.

[Vehicles.blend](Tools/Blender/Vehicles.blend) contains 34 export meshes. The taxi, sedan, van, SUV, delivery truck and sport hatchback adapt the [Kenney Car Kit](https://kenney.nl/assets/car-kit) models listed below under CC0. The bus, motorcycle and helmeted rider adapt the supplied Dhaka vehicle files `bus.glb` and `bike.glb`. [Transit.png](Unreal/Data/Art/Transit.png) comes from the bus artwork. The adaptations include six bus liveries, open side windows, local plates, separated rolling axles and the project’s seated occupants and signal lights.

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

The tea set, crate and fruit were simplified with meshoptimizer 0.24.0 before export. Keep the GLB mesh names from `shop_props` in `Unreal/models.py` with transforms applied in metres. The baker selects each mesh by name and ignores scene transforms.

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
