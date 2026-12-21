# Dhaka Life roadmap

Dhaka Life is an open-ended, offline life simulator. Create one character, choose a home in Dhaka and decide how to spend the day. The city keeps moving while you sleep, work, visit friends or spend an afternoon driving around.

**Next milestone — one photorealistic street in Banasree.** Gameplay phases 1–10 have reached playtest scope. Pause new gameplay features while we build and test the [graphics roadmap](#graphics-roadmap) on a playable 200-metre stretch of street. Keep the [ordinary day in Dhaka](#first-playable-milestone) as the gameplay test throughout.

The [project overview](README.md) and [Unreal guide](Unreal/README.md) describe the current build. G1 has a [packaged Road 5 baseline](docs/banasree.md). G2 is in progress on the same street.

## Starting a new game

1. **Create a character.** Choose a name, age, gender, appearance, clothing, country of residence, occupation and starting money.
2. **Choose a home.** Pick a neighbourhood on the city map, then an available residential building and apartment type. All 150 neighbourhoods have three starting buildings each.
3. **Start playing.** Begin inside the furnished apartment with a phone, wallet, keys and everyday belongings. Walk out whenever you like.

**Current build** — [Character creation and home selection](Unreal/README.md#play-on-mac) are playable. Apartment types vary the furnishings. Solo players can walk through the apartment door, take the stairs or lift and open the street gate. The gate connects the interior to the selected address on the street. Tap E to interact with doors, the lift and furnishings. N and the keys in your bag remain shortcuts.

The editable default is a 30-year-old man who lives in Canada, works as a professional and is visiting Dhaka. His apartment is in Banasree. Choosing Banasree sets a starting address. It implies no childhood history, family ties or personal connection to the area.

There is no storyline, mandatory mission, return deadline or prescribed ending. **World configuration and save management are deferred.** Leave the existing save behaviour alone for now.

## First playable milestone

Use Banasree, Hatirjheel and Rampura to test a day that crosses several systems. This is a playtest route. Players can skip, reorder or abandon any activity.

| Part of the day | What the player can do | What the game must remember |
| --- | --- | --- |
| Morning at home | Wake up, shower, change clothes, eat breakfast and take the lift downstairs. | The chosen outfit, food consumed and the apartment's street entrance. |
| Tea in Banasree | Walk to a tong, order tea, talk to another customer and exchange numbers. | Payment, the person you met and how the conversation went. |
| Afternoon at Hatirjheel | Drive there, park, walk by the lake and receive a message from the acquaintance. | Where the car is parked and whether the acquaintance is free later. |
| Dinner in Rampura | Agree on a meeting place, travel there, sit together, order and pay. | Both people's arrival times, the meal, the bill and the shared visit. |
| Back home | Buy groceries, return to the same building, put food away and sleep. | Purchases, remaining money, pantry contents and the next morning's plans. |

### How to tell if it works

- Complete the day through normal movement and interactions, without teleporting or switching to a household management screen.
- Decline dinner, stay by the lake or head home early. The acquaintance carries on with their day and the player can still contact them later.
- Repeat the trip in heavy rain. Travel time, fares and street activity should give the player a reason to reconsider the route.
- Start with a different character in another neighbourhood. Going home, finding a nearby shop and meeting people should work from that address.
- Check the next morning that the groceries, contact, spending and parked vehicle still match what happened.

## Development order

| Phase | Focus | Playable result |
| --- | --- | --- |
| 1 | Player and interaction | Create one character, switch camera views, move around, handle objects and talk to people. |
| 2 | Homes and buildings | Walk from an apartment to the street and back. Use furniture, appliances, stairs, lifts and gates. |
| 3 | Transportation | Drive, park, hire a ride and board a public service that operates independently of the player. |
| 4 | Food, shops and inventory | Order a meal, buy groceries, carry them home, store them and cook. |
| 5 | Social life | Meet someone, exchange numbers, arrange an outing and spend time together in the world. |
| 6 | Work, money and ownership | Earn money through playable work, rent a home and run a business that operates while you're away. |
| 7 | Recreation | Join a cricket match, play carrom or badminton and invite friends to participate. |
| 8 | Culture and neighbourhood life | See daily and seasonal events change opening hours, crowds, routes and social plans. |
| 9 | City infrastructure | Follow the consequences of a disruption across transport, homes, businesses and residents. |
| 10 | Citywide detail and polish | Expand neighbourhood coverage and improve character animation, vehicles, architecture, lighting and sound. |

Visual and performance work continues throughout. For the first milestone, one usable car, one working tea stall and one restaurant with shared seating matter more than a large catalogue of variants.

## How the game plays

### Movement and interaction

Use the same controls on the street, inside buildings and at home. Aim at an object or person to see the available action. Open a door, sit down, inspect a product, pick up a bag, put it on a table or hand it to someone. Support climbing and entering or leaving vehicles.

| Proposed controls | Action |
| --- | --- |
| WASD and mouse | Move and look around |
| Shift, Space, Ctrl | Sprint, jump, crouch |
| E, F | Interact, enter or exit a vehicle |
| V | Switch between first and third person |
| I, P, M | Inventory, phone, map |
| Tab, Esc | Quick actions, pause |

These bindings would change several [current controls](Unreal/README.md#play-on-mac). Update prompts and resolve conflicts when implementing phase 1.

### Home and personal needs

Give apartments usable kitchens, bathrooms, bedrooms, balconies and storage. Let players operate fans, lights and appliances, furnish rooms, invite people over and reach the rooftop or parking area. Later, let them view properties, negotiate rent, relocate, buy or let out a home.

Keep hunger, thirst, energy, hygiene, health, social satisfaction, comfort and stress forgiving. A long walk in the rain might make a shower and hot meal appealing. Leave room for an unplanned evening out.

### Getting around

Start with walking, a drivable car, negotiated rickshaw fares and public buses. Show the route, fare and likely travel time before a player commits. Add CNGs, ride sharing, motorcycles, scooters, bicycles, metro, rail and launches. Extend driving to buses, vans, trucks, rickshaws and boats.

Owned vehicles need handling, parking, fuel where applicable, maintenance, customization and resale. Keep the map useful for navigation while removing instant relocation from ordinary play.

**Current build** — [Solo transportation](Unreal/README.md#getting-around) includes a sedan parked near home, saved parking, route previews, a choice of rickshaw fares and a public bus that serves residents and players. The city map returns to your street position. The home shortcut remains available. Fuel, maintenance, resale and additional vehicle types are future work.

### Food and shopping

Give each establishment a menu or catalogue, opening hours, staff, stock and prices. A tea stall can serve someone standing at the counter. A restaurant needs seating, preparation time, table service and payment. Support takeaway, food delivery and shared meals.

Build out breakfasts of paratha, dal and dim, street snacks such as fuchka and jhalmuri, and meals such as kacchi and tehari. Extend shopping from kacha bazaars and groceries to clothing, electronics, pharmacies, furniture and vehicle dealers. Purchases can be used, stored, gifted or resold.

**Current build** — [Solo food and cooking](Unreal/README.md#food-and-cooking) includes timed restaurant orders, takeaway, grocery shopping, a saved pantry and three recipes. Phone delivery remains available. Broader retail and resale remain future work.

### People and the phone

Residents have their own schedules, money, relationships and memories. A stranger might offer directions. After a conversation, they might exchange numbers. A friend can initiate a call, introduce someone or arrange a visit. Let relationships develop through shared experiences, disagreements and reconciliation. Later, support romance, marriage and family life.

**Current build** — [Solo dinner plans](Unreal/README.md#dinner-with-a-resident) let you exchange numbers after a conversation, receive a message, choose a restaurant near a map destination and meet at the left table. You can split the bill or pay for both meals. The game remembers the contact, shared meals and latest receipt. Guest travel time is estimated. Other kinds of visits and group conversations remain future work.

Expand the [existing phone](Unreal/README.md#phone) as each service becomes playable.

| Purpose | Phone features |
| --- | --- |
| Keep in touch | Calls, contacts, messages, group chats, invitations and a calendar |
| Get around | Maps, traffic, transit, weather and ride booking |
| Manage money | Banking, mobile payments, transfers and mobile recharge |
| Find goods and work | Food delivery, marketplace, property listings and jobs |
| Discover the city | Local groups, events, news, camera and gallery |

### Work, skills and business

Give each job decisions the player makes directly. A driver chooses fares and routes. A delivery rider collects and delivers orders. A shopkeeper buys stock and serves customers. A photographer takes bookings and photographs events. Add restaurant work, office jobs, freelancing and property viewings.

Let players rent premises, buy equipment, choose suppliers, set prices and hire employees. Start with a tea stall or restaurant. Extend the model to retail, transport, delivery, property and manufacturing. Employees keep working while the owner is elsewhere.

Driving, cooking, fitness, communication, negotiation, photography, sports and professional skills improve through practice. Players can ignore careers and spend their time exploring.

**Current build** — [Solo work and rentals](Unreal/README.md#work-and-rentals) include courier pickups and handoffs, daily apartment rent, discounted prepayment and a leased tea stall. Serve customers yourself or hire a worker, choose suppliers and set prices. Named residents pay for tea from their wallets while you’re away. Other careers, property transactions and additional business types remain future work.

### Recreation and culture

Prioritize playable cricket, carrom and badminton. Expand to football, chess, Ludo, pool, fishing, swimming, kite flying, gym visits, photography, cinema, concerts and rooftop gatherings.

**Current build** — [Solo sports clubs](Unreal/README.md#sports-clubs) at all 150 district map pins offer a last-over cricket chase, five rounds of carrom and first-to-three badminton. Invite a contact when their schedule allows or join a local player. Results and shared games survive a reload.

Build daily rhythms around school runs, markets, office travel, azaan, prayer routines, street vendors and evening adda. Let Ramadan and iftar, Eid, Durga Puja, Pohela Boishakh, the Ekushey Book Fair, national holidays and winter pitha stalls affect the streets and residents' plans. Participation stays optional.

**Current build** — [Solo city events](Unreal/README.md#city-events) use the saved game clock. Pin a market, join an adda, eat pitha or visit a festival. Crowds slow traffic and affect rickshaw routes. Shop breaks, shorter Ramadan shifts, holiday visits and prayer windows change when residents can meet. Dates and times follow a fictional game year.

## Making the city work together

Keep the street network, population, traffic, weather, spatial audio, procedural buildings and Blender assets. Use the [resident journeys](Unreal/README.md#resident-journeys) and [household economy](Unreal/Economy.md) as starting points for shared systems.

| Current system | Planned change |
| --- | --- |
| New games have one configurable player. Older saves retain Maya and Rafi. | Connect the chosen address to a walkable building interior. |
| Household activity queues and a separate apartment view | Direct actions in furnished rooms connected to the street. |
| Residents and players share storefront stock. A noon supplier serves one restaurant per district. | Expand deliveries to more shops and products. |
| Resident wages follow scheduled shifts | Track attendance and apply the job's pay rules to actual work. |
| One independent public line per solo game and optional household lines | Expand the public network and add connections. |
| Launches move along the river | Arrivals bring passengers to the terminal, fill nearby rides and generate foot traffic. |

**Current build** — [Solo city services](Unreal/README.md#city-services) connect road flooding, lunch deliveries, resident purchases and apartment outages. Each district has one participating restaurant and tea counter. Residents and players draw from the same storefront stock. On tournament Saturdays, a host club attracts spectators and extra tea orders. Supply runs use timed road checks and an estimated detour. Individual delivery vans and utility networks are future work.

Use these situations to test phase 9.

- **A flooded road delays a supplier.** A restaurant runs short of ingredients, changes its menu and loses some customers to a nearby stall. The player can see why an item sold out.
- **An apartment building loses power.** Backup power determines which lifts and pumps work. Stored water lasts until residents use it up or pumping resumes.
- **A neighbourhood hosts a cricket tournament.** Residents rearrange plans, spectators gather and vendors see more demand. The player can join, watch or walk past.

Extend those connections to waste collection, construction, healthcare, education and changing rents. As coverage grows, revisit each neighbourhood at different times of day and check whether its businesses, crowds, architecture and sounds give players a reason to return.

## Phase 10 playtest

**Current build** — The solo [Local guide](Unreal/README.md#local-guide) covers 150 neighbourhoods and 300 shop entrances. Eight neighbourhood profiles set the mix of pavement furniture, canopy colours and busy hours. The guide uses live prices and stock. Its recommendations can cross district boundaries.

1. Start in Banasree at 08:00. Pin the tea counter from Maps. Follow the gold marker, match the canopy to the phone and listen for cups as the seller serves a customer. Enter and buy the suggested item. Reopen the guide to check stock.
2. Look up Rampura at lunchtime. Check the area and distance before setting out. Compare the kitchen during service and a Friday break. When a dish sells out, check which meal the guide suggests next.
3. Visit Old Dhaka in the evening. Watch the kitchen handoff and listen at the door. Come back after closing to compare the lanterns, pavement lighting and sound. Reverse the sedan and brake to check its lights and suspension.

## Graphics roadmap

Aim for the visual fidelity of a high-end open-world game at normal walking and driving distances. Use photographs and footage of Dhaka to judge how the streets, people and light should look. Keep the existing simulation, controls and saves working as the art changes.

### First visual milestone — 200 metres of Banasree

Choose a continuous route from a furnished apartment through its gate to a working tong and a restaurant. Include parked vehicles, moving traffic, pedestrians, trees, overhead cables, drains and worn road surfaces. The player should be able to buy tea, watch the handoff, walk to the restaurant, then drive back past both storefronts.

Start G1 by recording that route in the current packaged build. Repeat it in daylight, at sunset, at night and in monsoon rain. Save the camera positions, game time, weather, traffic conditions and display settings so each phase can be compared against the same scenes.

**G1 progress** — The [Road 5 replay](Unreal/README.md#road-5-graphics-baseline) follows two OpenStreetMap road segments through Avenue 03. The corner restaurant uses a mapped restaurant point. The apartment, tea counter, storefront art and services are simulated. Use the same route for both profiles and all four conditions. The photorealism and full-day playtests remain open.

**G2 progress** — In solo play, press C to carry a shoulder view from the flat to the street and into shops. The [shoulder replay](Unreal/README.md#shoulder-camera-playtest) checks the apartment door, stairs, crowd and tea handoff. At a busy counter, stop facing the exchange to [see both faces and the cup](docs/banasree.md#framing-the-tea-handoff). The player now has a separate material for close views. The four original outfits have revised shoulders, denser hair and working cloth and trim dyes. The [character review](docs/banasree.md#character-review) compares the same player before and after the changes.

[Maya and Rafi](docs/banasree.md#maya-and-rafi) use [Mint’s South Asian head models](MODEL_CREDITS.md#maya-and-rafi) on the shared gameplay rig. Both have sculpted hairstyles, stylized faces and animated eyes. Their first outfits are a woven red sari and an embroidered navy panjabi. [Compare the characters](docs/g2-casting.html) with the previous build. Other outfits and the crowd retain the Studio models.

The [Mac rendering retest](docs/banasree.md#mac-rendering-retest) met the timing and memory budgets on both profiles in all four conditions. G2 remains open for facial realism, garment fit and sustained testing after two earlier crashes during rendering.

### Graphics development order

Apply G1–G9 to the Banasree route first. Begin G10 once the street passes the [visual playtest](#visual-playtest).

| Phase | Focus | Playable result |
| --- | --- | --- |
| G1 | Rendering and performance | Establish a playable Apple M4 Mac profile and a higher-fidelity profile. Compare lighting, shadows, reflections and image stability on the same route. Set frame-time and memory budgets from the measurements. |
| G2 | Player and camera | Follow a realistically proportioned player with a shoulder camera that handles doors, crowds and tight corners. Check skin, eyes, hair and clothing at conversation distance. |
| G3 | Movement and interaction | Use motion capture and hand and foot placement to make walking, turning, climbing stairs, taking a cup and getting into a car feel natural. |
| G4 | Architecture and materials | Build modular apartments and shops with visible interior depth, weathered concrete, exposed brick, balcony grilles, air conditioners and hand-painted Bangla signs. |
| G5 | Street detail | Give the street uneven paving, patched asphalt, drains, tangled utility lines, posters, dust and litter. Keep kerbs and shop entrances walkable. |
| G6 | Vehicles and traffic | Inspect a sedan, rickshaw, CNG and bus up close. Show interiors, glass, paint wear, wheel contact and suspension reacting to damaged roads. |
| G7 | Vegetation, water and weather | Let wind move foliage, runoff collect around drains and tyres throw spray. Keep traffic and pedestrians visible through rain and haze. |
| G8 | Residents and crowds | Give nearby residents distinct faces, builds, clothing and gestures. Show customers queuing and vendors serving them. Use simpler distant characters that retain their appearance as they approach. |
| G9 | Lighting and colour | Balance sunlight, indoor light, shop signs, headlights and wet reflections. Keep faces and doorways readable as the camera moves between bright streets and shaded interiors. |
| G10 | Citywide rollout | Stream detailed assets as the player moves. Test a contrasting district such as Old Dhaka, then expand in batches across all 150 neighbourhoods while preserving local character and performance. |

### Producing the artwork

- **Build from local references.** Photograph or scan building fronts, paving, shop fittings and vehicles. Extend the [Blender library](Tools/Blender/README.md) with reusable parts at real-world scale. Record sources and licences in [model credits](MODEL_CREDITS.md).
- **Author materials for close views.** Use photogrammetry and tools such as Substance 3D Painter to capture colour, surface relief and roughness. Check how plaster, fabric, metal and asphalt respond to dry and wet conditions.
- **Develop characters at two levels of detail.** Use original stylized faces with expressive eyes and distinct profiles for the player and key residents. Test a lighter crowd rig alongside them. Fit saris, lungis, panjabis and everyday clothing to animated bodies and check cloth movement during interactions.
- **Test the Unreal rendering pipeline early.** The [current renderer](Unreal/README.md#citywide-rendering) builds much of the scenery at runtime. Compare it with meshes prepared offline for the same storefront. Evaluate Lumen, Nanite, Virtual Shadow Maps and temporal upscaling on each target profile before adopting them.

### Visual playtest

Use the packaged game and the G1 route. Repeat these checks on both profiles in all four lighting and weather conditions before expanding beyond Banasree.

1. **Compare the street with local references.** Capture the same views from the gate, tea counter and driver's seat. Check building scale, shop depth, material wear and the way light falls on faces and surfaces.
2. **Review the route in motion.** Walk and drive in both directions. Turn the camera at the counter and in the crowd. Look for sliding feet, missed handoffs, clipping, flickering shadows, repeated faces and objects appearing abruptly.
3. **Check the simulation.** Buy tea, verify the price and remaining stock in the Local guide, park and return home. Reload and confirm the wallet and parked vehicle still match. Repeat the [full-day playtest](#first-playable-milestone) to catch regressions outside the block.
4. **Check performance.** Record hardware, resolution, render scale, median and 95th-percentile frame times, peak memory and visible stalls. Compare with the G1 budgets, including the busiest wet-weather drive. Resolve regressions before rolling the assets out to more districts.
