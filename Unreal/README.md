# Dhaka Life for Unreal Engine 5.9

This Mac project runs the game in the DhakaLife C++ module. UnrealBuildTool uses its own C# build rules. The packaged game has no managed gameplay assembly, .NET host or Python dependency.

## Play on Mac

[PlayPackaged.command](PlayPackaged.command) launches the packaged game with Unreal's `-ansimalloc` option and accepts the preview flags below. If the app quits before the game appears, relaunch it. An intermittent Mac startup crash in Unreal's memory tracker has occurred with both Binned3 and the ANSI allocator.

After packaging, open `Saved/StagedBuilds/Mac/DhakaLife.app` to run the standalone game. Open [Play.command](Play.command) to run the project in game mode through Unreal Editor. The script selects Xcode for this process. It builds on first use. After changing gameplay C++, run `./build-mac.sh` from this directory to rebuild. Open [DhakaLife.uproject](DhakaLife.uproject) in Unreal Editor and press Play to work in the editor. The Entry level starts empty because the game creates the city at runtime.

A fresh game starts with one player. Click a field to replace its contents, use Shift for capitals and enter an age from 18 to 99. Country of residence and occupation are profile details. Starting money goes into your wallet. Choose a look, clothing colours and hair colour, then pick a neighbourhood on the map or browse alphabetically. Each address uses the pavement closest to a residential building. The three apartment types share a floor plan and have different furnishings.

Choose **Rent and move in** to start at home. Walk around the dining table with **WASD** and tap **E** at the wooden door beside the kitchen. Walk down the stairs or step onto the brass lift platform and tap **E** to ride. If the platform is on the other floor, tap **E** at the landing to call it first. Open the gate with **E** and walk through to the pavement. To return, look for **H** on the minimap and tap **E** at your address.

Near the stove, bed, shower, sofa, desk or plants, tap **E** or click the gold marker over the furnishing. The prompt along the bottom still works when the object is outside the frame. **N** remains a shortcut to step outside at your address or return home from anywhere. Open the bag with **I** to use your phone, wallet or apartment keys. These stay with you and leave all six purchase slots free. Closing the game during setup leaves the save untouched.

This build reads and writes **DhakaNative10** only. An earlier save opens character creation. Moving in and saving replaces that file. For a separate character, run `./Play.command -solo` from this directory to use `Solo.sav` alongside `Native.sav`. The two-person controls below apply to the Maya and Rafi household playtest.

- Walk with WASD or the arrows. Hold Control to jog or Shift to sprint. Drag or press Q and E to turn, including while standing still. Press **C** at street zoom to cycle between the right shoulder, left shoulder and centred views. In solo play this also works at home and inside shops. The chosen side follows you through the door. Press **F** indoors to restore the wide view.
- Press V or choose **Wardrobe** in Settings. Browse 28 looks per player and select clothing and hair colours. The household save remembers each look. Applying a purchased textile selects its colours again.
- Scroll to zoom. Double-click the map to return to street view. Solo players pin the clicked point and return to their original position. Two-person saves move to the chosen street.
- Press **T** to talk to the marked person, or click a nearby pedestrian, shopkeeper or customer. Pick **Say hello** or **Introduce yourself**, then choose a reply. The clock pauses during conversation. Press Escape to leave quietly or choose **Say goodbye**.
- Walk up to a storefront, resident, parked rickshaw or boarding bus at street zoom. Tap E or click the prompt to interact. Click an action to confirm. Escape closes the menu.
- Press I for the shared bag. In a two-person save, Tab changes who uses an item. Both controls also work at home.
- Press M and type a place name. Select a result to pin it or plan an outing. Two-person saves also offer Explore 3D.
- Press L to inspect residents and their schedules. Find a walker follows the nearest scheduled traveller.
- Press B to open bus lines. Start a route, pick two street stops at least 300 route metres apart and launch the line. Up to six services can share the household wallet.
- Press N to enter or leave the apartment. Tab switches housemates in two-person saves. Click Activities to plan activities, order food or call a neighbour. Two-person saves also support A for Activities. F restores the apartment camera. Use Fit to see all the furniture.
- Space pauses. Keys 1, 2 and 3 select speed. Escape closes panels, clears tracking or opens settings.
- Start with `./Play.command -home` to go directly to the apartment.

### Getting around

Solo characters have a sedan and an independent public bus line near their chosen home.

- **Drive and park.** Press **M → Pin destination** before setting off. Walk up to the car and press **F**. Hold **W** to accelerate, **A/D** to steer and **S** to brake or reverse. Release the pedals to coast to a stop. Press **F** to park and step onto the pavement. **M → Find my car** pins its position. Rain and fog reduce the top speed.
- **Hire a rickshaw.** Press **B** on foot or tap **E** beside a parked driver. Pick a destination to preview the route. The gold dot marks the destination. Accept the quoted price or bargain for a lower fare and two extra minutes. The discount is smaller in rain. Payment comes out of the travel budget on confirmation. Watch the journey, use **2** or **3** to speed up time, or press **Esc** to get off early without a refund.
- **Catch the public bus.** Press **B → Pin terminal** for the home end of the route. **Fit route** shows stops and the moving bus. Return to street view and tap **E** beside the bus while it boards. Check the direction, fare and estimated time before paying. Walk or press **Esc** to get off early. The service runs both ways, stops even without a request and carries residents. It cannot be retired and pays no household income. You can still run six lines of your own.

Parking survives a reload. Saving during a drive or ride returns you to a nearby pavement on load. The home shortcut **N** remains available on foot.

### Spatial sound

In Settings, adjust **Music**, **Dialogue** (street conversations and neighbour encounters), **City** (spatial sound including crowd murmur) and **Effects** (thunder, purchases and actions) in 10% steps. These levels and the **Ambience** switch are saved on this Mac. The **Music** switch stays with the household. The switches leave the levels intact. During a voiced reply, the game eases down the music, chatter and thunder, then restores them as the line ends.

The listener follows the person on screen. Turn the camera to hear a bus, a rickshaw or a launch move between your ears. Buildings soften and muffle sounds behind them.

At Sadarghat, listen for ferry engines and horns along the Buriganga. Approach a market trader during opening hours and press **T** for a conversation in Bangla. Walk from asphalt to paving, then into a tea house. Rain patters on the roof and the street gets quieter as you walk away from the door. At home, try cooking or listening for the evening television.

Run `./test-native.sh --audio` to check the stereo mixer and write a listening preview to `Saved/DhakaSoundscape.wav`. The preview includes a scripted traffic crossing and five scenes driven by the simulation. It isolates ambience from the soundtrack, encounter dialogue, thunder and interface effects.

[soundscape.py](soundscape.py) builds the mono source clips during `prepare.py` using Python and FFmpeg. [prepare.py](prepare.py) stages [80 replies in colloquial Dhaka Bangla](Data/Media/Dialogue/CREDITS.txt) as mono 44.1 kHz PCM. The game shares eight fictional voices generated with OpenAI Sound across the city. [Dialogue.h](Source/DhakaLife/Dialogue.h) assigns a resident the same voice on the street and at dinner, and a vendor the same voice outside and inside the shop. Assignments survive reloading without changing the save format. Ask about the speaker’s interests or cricket for a follow-up question. The rain topic appears during rain. Directions and personal details appear as text. Streets, shops and televisions do not start spoken exchanges on timers.

The ten named neighbours each use a different OpenSLR 53 speaker. [contacts.json](Data/City/contacts.json) sets the English translation, the reply, the shared activity and the number of the [voice file](Data/Media/Voices). Use **Listen again** on the phone to replay the line before answering. The speaker IDs, original transcripts and edits are in [CREDITS.txt](Data/Bangla/CREDITS.txt).

Keep the [recording credits](Data/Bangla/CREDITS.txt) and [CC BY-SA 4.0 licence](Data/Bangla/LICENSE.txt) with the edited audio. The sound baker copies both into `Content/Runtime/Bangla` for distribution. Keep `Content/Runtime/Foley-CREDITS.txt` alongside them. The [environmental recording credits](Data/Foley/CREDITS.txt) list the sources and edits for shoes, crowd murmur, tin roofs, frying, wet tyres, the bus and the CNG. The music stays stereo at 44.1 kHz. The 51 mono clips in the spatial bank use 8.24 MiB of 24 kHz PCM.

[Soundscape.cpp](Source/DhakaLife/Soundscape.cpp) positions sources, checks rotated building footprints and follows animation contacts. [SoundMix.cpp](Source/DhakaLife/SoundMix.cpp) renders stereo on Unreal’s audio thread. The game uses up to 32 simultaneous sources plus short fades. Shops simulate the sound coming through the entrance because local traffic stops running during a visit.

#### Checking the complete mix on Mac

After `./build-mac.sh --package`, run these separately from `Unreal/`.

```sh
python3 capture-g1.py --audio --profile M4 --condition day
python3 capture-g1.py --audio --profile M4 --condition rain
./PlayPackaged.command -DhakaAudioSmoke -DhakaProfile=M4 -DhakaRecordAudio '-ExecCmds=t.MaxFPS 20'
```

The first two commands keep `DhakaMix.wav`, the game log and frame times together in a new run directory. The summary reports the peak before 16-bit conversion and rejects silence or clipping. Road 5 uses scripted movement steps, so fast playback compresses the walk.

The third command stages a neighbour encounter, replays the line during thunder, walks to the Banasree tea house and drinks the purchase while the chime plays. It turns the camera at the counter for at least two minutes and runs long enough for two music loops. It uses a temporary household. Listen near 71 and 142 seconds for gaps. Add `-DhakaRecordAudio` to a normal play session for the same master recording. Quit normally to write `Saved/DhakaMix.wav` in the Mac app container. Each direct run replaces that file. Recording holds the output in memory until exit, so use short sessions.

### Phone

Press **P** or click **Phone**. In a two-person save, tap the portrait to switch between Maya and Rafi. The phone also has controls for game speed, the apartment, the shared bag and settings. Choose **All apps** to return to the grid. Press **Escape** or click outside the phone to close it. During an outing, reply to the message to continue.

The street minimap faces north. The chevron points in the direction of the camera. A gold pin marks your destination or points toward it at the map edge. Near the destination, the pin becomes a small dot. The distance appears below the name. Distances are straight-line estimates. Click the map to change or clear a pin. Pins last for the current session.

| App | What you can do |
| --- | --- |
| Maps | Search, pin a destination, explore it in 3D, plan an outing or open the citywide map. While searching, letter keys enter text. |
| Messages | Chat or share dinner with your housemate. Join an outing to meet a neighbour and reply when they get in touch. |
| Wallet | Check spending by category, reserves and bills. Transfer Tk 100 or 500 between cash and savings. |
| Transport | Book a nearby ride while on foot. Plan, track or retire a bus line. |
| Careers | Take a design commission, practise design or pin a mill. Solo players can also find courier jobs and run a tea stall. |
| Marketplace | Order food, locate shops, check the bag, redecorate or upgrade your apartment. |
| Calendar | View each housemate’s estimated schedule, add or cancel plans and check daily events. In solo play, open **City events** for local activities, festivals and shop hours. |
| Camera | In a 3D view, drag to turn, scroll to zoom and press **Space** or click **Take photo**. The game saves a PNG without the HUD under `Saved/Screenshots` in the platform folder. |
| Contacts | Message family, call neighbours you’ve met, pin businesses and inspect residents’ schedules. |

### Local guide

In solo play press **M**, select a neighbourhood and choose **Local guide**. Check both shop cards for the keeper, nearest map label, distance from you, stock and price including any regular discount. Choose **Pin tea counter** or **Pin kitchen** and approach the matching striped canopy. Press **E** at the entrance. A pin leaves your character in place.

Each of the 150 neighbourhoods has two recommendations. The tea counter is chosen near the district pin. The kitchen is the restaurant on the district's lunch supply route. The closest available shop can be in another area, especially in residential districts. Distances are straight-line estimates. The tea counter in City services is chosen near the kitchen and can differ from the guide.

Look for **Busy now** during morning or afternoon tea, lunch or dinner. A stocked counter hangs two lanterns during its rush. Watch for cups and takeaway boxes changing hands, and listen for crockery at tea counters or frying at kitchen doors. The outdoor customers are scenery. The guide reads the same stock as purchases inside the shop and switches dishes when one sells out. Breaks and closures follow the game calendar.

[Streetscape.cpp](Source/DhakaLife/Streetscape.cpp) sets the colours, decorative pavement objects and fictional rush hours for eight profiles. Returning after dark also shows the difference between an active counter and a closed shop. The sedan now pitches as you accelerate and brake. Reversing turns on two white lights and raises the engine pitch with speed.

### Rendering performance and 3D resolution

Press Escape to open Settings. **Full effects** is the default. **Performance** shortens the shadow distance, uses two shadow cascades, and skips ambient occlusion, bloom, screen-space reflections and the mirrored view of the river and wet roads. Water still moves. The population, traffic, models, animation and resolution stay the same. The game remembers this choice separately from the household.

Choose a **3D resolution** to adjust the pixel count independently. The game uses Retina pixels for the HUD and menus at every scale. **Auto** adjusts to window size, aiming for about 3.3 million scene pixels between 50% and 100%. For example, a 2880 × 1800 window renders the city at 2304 × 1440 with Auto. Choose **100%** for full detail or a lower percentage for a higher frame rate. The setting takes effect immediately and is saved locally in `GameUserSettings.ini`, independently of the household.

`Play.command` requests a 2880 × 1800 window, equivalent to 1440 × 900 points at 2×. Unreal picks a smaller size when needed. To choose an output size in pixels, use `./Play.command -ResX=2560 -ResY=1600`. Offscreen tests default to 1440 × 900 unless you specify a size.

The native save is `SaveGames/Native.sav` under Unreal's project Saved directory. The game saves every 30 seconds and at normal exit. For editor game mode this is usually `Unreal/Saved/SaveGames/Native.sav`. Packaged games use the platform-specific Saved directory. The loader validates the complete file before applying a solo or household save. Indoor visits, regular customers and daily purchases are matched by site position, model and sign. If a building disappears after a rebake, the player resumes outside. The player resumes on the pavement after saving aboard a bus. Named residents keep their place in the queue or on board, paid fares and recent journey history.

## Household economy

Press **K**, click the cash balance or open **Wallet** for today’s budget and seven days of cash flow. Standard housing, utilities and the pantry cost Tk 908 per day. Furnished and Premium rentals cost more in new solo games. Plans reserve cash immediately. Bills use only unreserved money and carry over any unpaid balance. Deposits and withdrawals move money between accounts without affecting household income.

At home, open Activities to earn Tk 300–361 per design commission or cook using pantry ingredients. Delivery prices include a Tk 15 fee. A bus line pays a 20% share of positive operating margins after diesel and crew costs. The [economic data notes](Economy.md) describe the Dhaka price and wage sources, dates and game assumptions.

## City services

In solo play, open **P → Calendar → City services**. The top card follows your apartment wherever you go. Below it you can pin the delivery road, restaurant or tea stall for your home district. Use **Show nearby deliveries** when exploring another district. Inside a participating shop you see its own supply area. Each district uses a different pair of existing counters, sometimes across a district boundary.

**Try the first Monday in Banasree.** Choose building #1 and look at City services around 12:20. The noon van is late, the power is out and the lift is off. Check the menu at Hotel Neelima and try the tea stall if egg fried rice has sold out. Check again at 14:00 for power and at 15:00 for the delivery.

- **Roads and lunch.** Rickshaw routes favour drier roads. At 12 cm or more on the delivery lane, the supplier checks again in 30 minutes and takes a detour by 16:00. A delivery restores five portions of egg fried rice. From 11:10 to 12:30 named residents order from the same stock as you. If rice runs out they may spend their money on milk tea instead. The phone shows the latest customer who switched. Weather and demand continue while you are away.
- **Power and water.** Flooding at the noon check cuts local power until 14:00. On dry days some districts have maintenance from 18:00 to 20:00. Building #1 has no generator, #2 backs up the pump, and #3 backs up the pump and lift. A moving lift finishes its trip. You can always take the stairs. Neighbours use 15 litres every 15 minutes from the shared 120-litre tank. A shower uses 30 litres when it starts. Queued showers wait if the tank runs low. A powered pump adds 10 litres per minute.
- **Cricket.** On Saturdays without a seasonal event, check **Calendar → City events** for the 14:00–18:00 tournament. The host rotates between Banasree, Rampura, Dhanmondi and Mirpur 1. Within 12 metres, watch for 15 minutes or play a 20-minute last-over chase. Residents fit visits around their schedules. Spectators buy tea and staffed stalls within 320 metres serve twice as often.

## City events

In solo play, open **P → Calendar → City events** to see the current or next neighbourhood activity and the next seasonal gathering. Tap **Pin** to mark the location. Walk within 12 metres and tap the street banner or reopen **City events**. A gold button appears when you can take part. Each visit takes 15 game minutes. Finish your current plan first and leave at least 15 minutes before the event ends.

Try breakfast during the first morning’s school run, jhalmuri from an afternoon vendor or a free evening adda. Food comes out of your wallet and restores hunger. Shared time improves social satisfaction and fun. You can also walk past and carry on with your day.

| When in the game year | Where to go |
| --- | --- |
| December and January | Find winter pitha stalls at any district pin. On 16 December, head to Suhrawardy Udyan for Victory Day. |
| February | Browse the Ekushey Book Fair at Bangla Academy. |
| 1–30 March | Ramadan crowds gather before sunset. Share iftar at a district pin from sunset onwards. |
| 31 March–1 April and 8–9 June | Visit neighbours for Eid. Shops open at 11:00. |
| 14 April | Join Pohela Boishakh at Ramna Park. |
| 4–8 October | Visit Durga Puja at Dhakeshwari Temple. |

The calendar repeats every 365 days from 1 May. Movable festivals have fictional dates. Azaan notices and prayer windows use approximate game times. Residents have different routines. Some reserve time for prayer or family visits, and some finish work earlier during Ramadan. Check the times offered for dinner and sports invitations.

Look for busier pavements, shop decorations and slower traffic. Rickshaw drivers can take a longer road to avoid crowds. Pin an active landmark festival and open **B** to check for a ride within the usual distance and flood limits. Public buses keep their routes.

Shops normally serve from 06:15 through 21:50. Weekend markets can open earlier, and festival days extend service to 23:00. Check the calendar for Friday prayer and iftar breaks. Staffed tea stalls also pause. A parcel stays valid during a break and expires after the day’s final closing time. Existing two-person households keep their original hours.

## Sports clubs

In solo play, open **P → Messages → Sports club** to pin the nearest club. Each of the 150 districts has a meeting point at its map pin. Approach on foot within 12 metres. Tap **E** at the sports club prompt or reopen the phone page if another interaction is closer.

Choose a game and **Join** to play against a local, or invite a resident after you [exchange numbers](#dinner-with-a-resident). The club shows the estimated wait for each contact. Someone with a dinner booking or no free slot in the next two hours is busy. The clock advances by the wait plus 20 game minutes when you join. Matches are free.

- **Cricket** — Chase 12 in six balls with two wickets left. Press **Space** to face each ball. As it crosses the gold line, press **1**, **2** or **3** for the left, centre or right lane. The closer you get to the line, the more runs you score.
- **Carrom** — Take five shots each. Click the lower baseline to position the striker, then click on the board to aim. Brown dots show the first coin’s direction. Choose power and press **Space** to strike. Pocket any coin for a point, the red for two. Pocketing the striker costs a point.
- **Badminton** — First to three wins. Press **Space** to start a rally. As the shuttle reaches the line, press **1**, **2** or **3** to aim left, centre or right. Move the opponent to one side, then time a smash to the other.

The on-screen buttons also work. **Esc** leaves a match. Finishing increases fun and social satisfaction, and playing with a contact improves affinity. The club tracks completed matches and wins. Contact profiles show games played together. Leaving early or reloading mid-match keeps the elapsed time and gives no result.

## Work and rentals

New solo characters rent their chosen apartment. The move-in screen shows daily rent including utilities. Standard costs Tk 668, Furnished Tk 768 and Premium Tk 868. The pantry costs another Tk 240 per day. Open **P → Marketplace → Apartment rental** to prepay three nights at a 10% discount. Only the pantry is due on those nights. Daily rent resumes automatically.

Open **P → Careers → Courier jobs and tea stalls** and pin a nearby tea shop. Press **E** to enter, walk straight to the counter and press **E** again. Check **Calendar → City events** for today’s hours.

- **Courier work.** Choose **Pick up a delivery** and compare distances and pay. Collect one sealed parcel, follow its gold pin to the exact shop and hand it over at the counter with **E** by the displayed deadline. The parcel travels separately from your bag. Reopen Careers to pin it again or cancel. Only completed deliveries pay. Every three handoffs raise your level up to seven.
- **Tea stall.** Choose **Rent tea stall** to lease one counter for Tk 60 through midnight. Buy a kettle and supplies, then set a cup price. Press **E** at your counter to serve a named buyer in five minutes. Hire an employee to keep selling while you’re elsewhere. Reopen **Careers** to check stock, reorder, change prices, release staff or end the lease. The regular shop menu stays available alongside the stall.
- **Midnight.** Home bills come first. If you can’t cover the next Tk 60 the stall pauses and keeps its equipment and supplies. Renew through **Manage stall**. Ending the lease gives up those items without a refund. **K** shows delivery income under Work and the stall’s net cash flow separately.

## Dinner with a resident

In solo play, press **E** beside a named walker or at the left table of a tea shop or restaurant with a named customer. Choose **Talk to** at a table, then **Introduce yourself**. Choose **Exchange numbers** in the same conversation. A message arrives about half an hour later in game time. You can also initiate plans yourself.

1. Select an area such as Rampura in **Maps**. Open **P → Messages → Acquaintances**, choose your contact and tap **Dinner plans**.
2. Choose a restaurant and time. The guest needs a free hour plus estimated travel time around their other commitments. Dinner starts at 18:00 or later. You can decline, or use **Calendar** to cancel or pin the entrance again.
3. Travel there yourself. At the left table press **E** to wait if you arrive early. The guest leaves after an hour if you miss dinner. Cancelling ahead avoids the loss of affinity.
4. Choose a meal and **Pay for both** or **Split**. Splitting requires enough cash in the guest’s wallet. Both options use two portions. Your share appears in the food budget.

The contact’s dinner screen shows the latest shared receipt, including both arrivals. Only one dinner can be booked at a time. The guest appears at the restaurant at the agreed time. Their journey is estimated offscreen.

## Food and cooking

In solo play, open **P → Marketplace → Find local shops**. Tap a **Restaurant** or **Groceries** listing to pin its entrance.

At a restaurant, walk to a table and press **E**. Select a meal to review the price and time before paying. Dining advances the clock by 20 minutes, including 10 minutes of preparation. You stay seated until you move. Takeaway takes 10 minutes and uses one bag slot. The counter also sells takeaway. Tea and snacks are available right at the counter.

At Natun Bazaar, Nagar Plaza, Janata Store, Sabuj Store or Mayer Doa, buy rice, chicken or milk. The three stores also carry toast. Buy several items in one visit, then press **E** to close the list and **I** to check your bag. Select **Options** on raw ingredients or unwanted gifts to discard one without a refund. At home, press **E** beside the stove and choose **Put away food from bag**. Food and drinks move in bag order until the six pantry slots fill. **View pantry** lets you take items back.

| Recipe | Ingredients | Game minutes |
| --- | --- | --- |
| Morog polao | Rice and chicken | 45 |
| Payesh | Rice and milk | 30 |
| Milk toast | Toast and milk | 10 |

Each recipe reserves one purchase of each ingredient. Cancelling releases both. Finishing uses them, feeds your character and improves cooking skill and mood. Pantry contents and cooking progress survive saves. **Basic meal** still uses the daily staples covered by household bills.

## Street interactions

Start at Sadarghat and walk toward Shital Tea House. When its name appears, tap E or click the prompt to enter. Use WASD or the arrow keys inside. Drag to adjust the view, scroll to zoom and press F to reset it. Walk to the counter and tap E to order milk tea for Tk 20 or pack it for later.

Move next to a café table and tap E to order there. Eating or drinking seats you until you move. In retail shops, approach a display to browse. The counter and displays share that shop’s inventory. Walk back to the entrance mat and press E to leave, or choose **Exit to street** at any time. The game keeps your original street position and camera direction.

[Interiors.cpp](Source/DhakaLife/Interiors.cpp) provides furnished rooms for the 16 street building models. Homes open to shared lobbies, hotels to dining rooms and mills to their packing counters. Outdoor fruit stalls serve you directly. Standalone landmarks and map-only venues have no doorway through this system.

Each shop starts the day with five of each product, or two for apparel, gifts and flowers. At midnight all stock replenishes. In solo play residents also draw from these counters. The [lunch delivery](#city-services) replenishes egg fried rice at participating restaurants during the day. Other sold-out products stay unavailable at that address until midnight, including across saves.

The clock pauses while the menu is open. Spending respects money reserved for household plans. Finish pending outings before starting another timed action.

- Most counters open from 06:15 through 21:50, with [calendar changes](#city-events) in solo play. The bag holds six purchases. Food and drinks restore needs. Gifts go to the other housemate. Applying a textile consumes it and changes the selected character’s clothing colours.
- At a bank, transfer Tk 100 or 500 between the household wallet and savings. A salon visit improves cleanliness and mood. A free housemate with at least 25 energy can earn Tk 53 for an hour of packing at a mill.
- Introduce yourself to a scheduled walker, view their day or ask for the bearing and straight-line distance to a landmark. Each resident remembers conversations and gifts separately for each housemate. Background walkers can chat and give directions. Only named residents keep relationship history.
- Parked rickshaws and travel agencies offer up to four nearby destinations. In two-person saves, choosing a fare advances time and moves the player to the destination. Tap E beside a household bus while it boards to ride to the terminal. Escape or walking gets you off early.

[Interactions.cpp](Source/DhakaLife/Interactions.cpp) builds the actions for the current target. [shops.json](Data/City/shops.json) sets sign positions and names. [stock.json](Data/City/stock.json) maps sign names or shop types to up to five [catalog](Data/City/catalog.json) IDs. A sign name takes precedence. Keep item IDs stable across saves.

## Road 5 graphics baseline

The [G1 route and results](../docs/banasree.md) cover 200 map metres of Road 5 in Banasree. The packaged Mac game accepts two launch presets. Use `./PlayPackaged.command -DhakaProfile=M4` for Performance at 75% scene resolution or `./PlayPackaged.command -DhakaProfile=High` for Full effects at 100%. These flags override the initial display choices for this launch. Normal play keeps the existing display controls and save paths.

After packaging, run these commands from `Unreal`.

```sh
./test-native.sh --g1
python3 capture-g1.py
```

The native check follows the same inputs in all four conditions with both the original cameras and the G2 shoulder camera. It checks Road 5 against the street graph, pays for tea, drives back, returns home and reloads a temporary save to check the wallet, stock and car. It does not time the GPU.

The capture command runs eight separate processes, one at a time. It uses a fresh directory in the Mac app container for each process and copies the evidence to a new folder under `Saved/G1`. Open the generated `index.html` locally to compare matching views. The camera selector includes consecutive frames from the driver’s seat. Expand **Compare frame times along the route** to see each section’s median, 95th percentile, stall count and slowest frame. The frame number points to the same row in the raw log. Compare the generated `checkpoints.csv` with [the recorded route](../docs/g1-checkpoints.csv) before interpreting a performance change. A different camera or traffic count changes the workload. `summary.json` holds the hardware, route and drive statistics and checkpoint records. Each subfolder contains the lossless images, `game.log` and `frames.csv`. Use `python3 capture-g1.py --condition rain` for a paired wet-weather run. Adding `--profile M4` or `--profile High` restricts capture to one profile and skips the comparison page.

The report marks individual measurements above the [provisional G1 budgets](../docs/banasree.md#provisional-budgets-for-the-next-graphics-pass). Check `budget_misses` in each `summary.json` entry for the exceeded limits. The drive has its own 95th percentile. A few stalls over 50 ms can still occur in a run that meets all limits.

To diagnose a slow section, run `python3 capture-g1.py --shoulders --condition night --gpu-stats` or substitute `rain`. Expand **Unreal CPU and GPU timings** in the report. Each run saves Unreal’s raw `engine.csv` and the per-section medians and 95th percentiles under `engine.legs` in `summary.json`. The script aligns the engine’s frame intervals with the replay, skips warmup and screenshot readback, and stops profiling just before exit so Unreal can finish writing. The counters overlap and GPU results can arrive several frames late. Compare sections across builds with the same flags. Rerun without `--gpu-stats` for the budget check.

For [Mac shadow comparisons](../docs/banasree.md#mac-shadow-culling), compare `engine.outdoor_shadow_depth` in each profiled `summary.json`. It pools the GPU time spent drawing shadow maps across measured walking and driving frames. Check `outdoor` for total frame times and `reduced_effects_intervals` for changes in lighting quality.

For the [loaded monsoon check](../docs/banasree.md#high-monsoon-under-load), run `python3 capture-g1.py --shoulders --condition rain --profile High --cpu-workers 3`. With `--gpu-stats`, the raw file also records `GameThread/DhakaConsume` and its nested timings for drawing people, changing outfits, loading geometry, weather and reflection capture. The reflection counter measures CPU submission time. Use the GPU pass timings to assess rendering cost.

To investigate [stalls on foot](../docs/banasree.md#outdoor-stalls-on-foot), add `--repeat 3` to the loaded monsoon command. The same compression workers run throughout the series. Each launch writes its own `run-01`, `run-02` or `run-03` directory. Compare `legs.return` in each `summary.json` with `outdoor_on_foot`, which pools the gate, walk, handoff, corner, board and return legs. Check `drive` separately and keep `slow_frames` for pauses at indoor transitions. Use `--cpu-workers 4` for a separate stress series.

Under sustained street load, High temporarily reduces lighting and reflection passes at the selected resolution. Check `reduced_effects_intervals` for how often that happened. In profiled runs, `DhakaStreetBusy` marks the affected frames and `DhakaDeferredPoses` counts background poses held for one frame. `GameThread/DhakaCaptureMirror` measures only frames that submit a new mirrored view.

To measure distant pedestrians, run `python3 capture-g1.py --shoulders --condition rain --profile High --gpu-stats` and repeat with `--full-poses` to disable pose sharing in the same package. The control retains the existing one-frame deferral policy. Compare `GameThread/DhakaDrawPerson` under `engine.legs` in each summary. It covers game-thread work for all characters. Where available, `shared_walkers_median` gives the median number using the pose cache per frame. The raw counter is `DhakaSharedPoses`. Check the gate, pavement and driver images for matching clothes, silhouettes and carried props.

For a visible replay, use `./PlayPackaged.command -DhakaG1=day -DhakaProfile=M4`. Replace `day` with `sunset`, `night` or `rain`. The script controls the player, hides the HUD and quits on completion. Direct replays reuse the packaged game's `Saved/G1` folder. They never load or write a household. The camera at the tea handoff and the driver’s eye are inspection views available during the replay only.

### G19 Banasree showcase

Use [capture-g19.py](capture-g19.py) to compare two packaged builds on the [same walk and drive](../docs/banasree.md#g19-banasree-showcase). Install FFmpeg with libx264 and ffprobe. Use a new comparison directory for each pair. First run these commands with the starting build installed.

```sh
python3 capture-g19.py Saved/G19/before
python3 capture-g19.py Saved/G19/before --condition day --left
```

After making changes and running `./build-mac.sh --package`, record the second build and open `Saved/G19/index.html`.

```sh
python3 capture-g19.py Saved/G19/after
python3 capture-g19.py Saved/G19/after --condition day --left
python3 capture-g19.py Saved/G19/after --condition rain-evening
python3 capture-g19.py Saved/G19 --review
```

The default High run records daylight, sunset, night and afternoon monsoon rain. Use `--profile M4` on every command for the Performance profile. The separate `rain-evening` study visits the counter just after sunset. The `--left` run switches shoulders before the exchange and saves only the handoff still. All runs use a temporary user directory and the ordinary Road 5 controls. The replay hides the HUD and uses the existing driver’s-eye inspection view on approach to Avenue 03.

Each recording includes package hashes, the street geometry and checkpoint details in `record.json`. The full `frames.csv` records the camera, clock, weather, visible character count, traffic and simulation step. The player holds a 100 ms walk step for two frames and a 50 ms step for one. The comparison rejects mismatched timing, weather, dimensions or route legs and counts differences in camera and population fields. Keep both folders beside the HTML page when moving the report.

Movie capture locks the requested display profile so that screenshot readback cannot trigger reduced effects. The silent films play at 20 fps. For GPU and frame pacing measurements, run `python3 capture-g1.py --shoulders` separately with normal adaptive effects.

### G20 painterly shading

[Paint.ush](Paint.ush) defines the colour transitions. [SurfacePaint.py](SurfacePaint.py) connects the same world normal and two parameters to the cast, both earlier character materials, props, vehicle glazing and exteriors. `PaintSun` carries the direction toward the sun and the strength of the colour change. `PaintShade` blends the Ink and River swatches as rain falls. Its alpha tracks outdoor wetness. Clothing continues to dry on each character's own schedule.

Keep finish values constant across each triangle. In `M_Dhaka`, 81 selects canopy fabric, 82 painted wood and 75 brass. Finish 245 selects smooth glaze on props and satin paint on vehicles. The exterior material has its own codes, including 74 for brass and 77 for printed panels. The surface shader leaves the cutout masks and shadow passes alone.

To compare against retained G19 captures, run these commands from `Unreal` with a fresh output directory. Open `Saved/G20/timing/index.html` and select the earlier build in the comparison menu. Check the gate lettering, the seller's cheek and bangles, the customer's sleeve and the cup rim. Use the [showcase recorder](#g19-banasree-showcase) for a moving comparison.

```sh
./test-native.sh --g1
./build-mac.sh --package
python3 capture-g1.py --shoulders --before Saved/G19/timing --output Saved/G20/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --output Saved/G20/load
```

### G60 Package and report

[Matched films and frame times](../docs/g60/index.html) · [Release checks and exceptions](../docs/g60/README.md) · [Rebuild the evidence](compare-g60.py)

For a full build in a fresh checkout use `./build-mac.sh --package`. For a source-only build on the review Mac follow the [G56 staging procedure](#g56-working-river) with final G58 as the base. Recompile Stage, World and StreetLife for **both** targets, verify the new object paths in each link response and check the signed executable hash differs from the control. Verify both runtime copies, all five cooked files in both locations and the strict signature. Select the new stage with an absolute `DHAKA_MAC_STAGE`. Leave old build folders intact.

Use Bash in Unreal. The comparisons use retained G35 movies and G58 raw logs. Substitute fresh output directories for retries. The release used cached native objects for unchanged sources, new links and isolated save fixtures. The commands below use the equivalent individual native suites.

```sh
set -euo pipefail
out=$(mktemp -d Saved/Release-XXXXXXXX)
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --m1 --m4 --m5 --traffic --g1 --g10 --g16 --g17 --g44 --g{48..57}; do
    bash test-native.sh "$suite"
done
bash test-native.sh --g58 | sed -n '/^link,/,$p' > "$out/Boundaries.csv"
bash test-native.sh --g58 | sed -n '/^link,/,$p' > "$out/repeat.csv"
bash test-native.sh --g58-returns | sed -n '/^link,/,$p' > "$out/Returns.csv"
bash test-native.sh --g58-survey | sed -n '/^link,/,$p' > "$out/BoundarySurvey.csv"
cmp "$out/BoundarySurvey.csv" Saved/G58/streets.csv
python3 -B capture-g15.py --output "$out/high"
python3 -B capture-g15.py --profile M4 --output "$out/m4"
python3 -B compare-g60.py "$out" "$out/report" --section coverage

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
mkdir "$out/films"
ln -s ../timing/run-01 "$out/films/timing"
python3 -B capture-g35.py "$out/films/motion"
python3 -B compare-g60.py "$out" "$out/report" --section films --motion "$out/films/motion"
```

The film schedule can also come from G58 run 1 if its state hashes match. The comparison checks the clean recordings against the **new** timing logs either way. Keep FFmpeg and other tests out of the timed series. For the extra profiler runs, set `G60_CONTROL` to the unchanged signed stage, then run the following from the same shell.

```sh
python3 -B - "$out" <<'PY'
import os, runpy, sys
from pathlib import Path
g = runpy.run_path('capture-g1.py')
out = Path(sys.argv[1]) / 'profile'
out.mkdir()
stages = dict(before=os.environ['G60_CONTROL'], after=os.environ['DHAKA_MAC_STAGE'])
with g['background_work'](3, Path('Content/Runtime/Dhaka.dhk'), out):
    for build, n in [('before', 1), ('after', 1), ('after', 2), ('before', 2)]:
        os.environ['DHAKA_MAC_STAGE'] = stages[build]
        folder = out / build / f'run-{n:02d}' / 'High-rain'
        g['capture'](folder, 'High', 'rain', shoulders=True, timing_only=True, gpu_stats=True)
for light, order in [('sunset', ('before', 'after')), ('night', ('after', 'before'))]:
    for build in order:
        os.environ['DHAKA_MAC_STAGE'] = stages[build]
        folder = out.parent / 'gate' / build / f'High-{light}'
        g['capture'](folder, 'High', light, shoulders=True, timing_only=True, gpu_stats=True)
PY
python3 -B compare-g60.py "$out" "$out/report" --section timing
cp ../docs/g60/index.html "$out/report/"
```

Keep the [G47 comparisons](../docs/g47/README.md) and [G59 reference findings](../docs/g59/comparison.md) separate from this release test. The [optional sessions](../docs/g59/README.md) remain available.

### G58 Travel across boundaries

[Compare the 32 crossings](../docs/g58/index.html) and [read the results](../docs/g58/README.md). Each street has forward and reverse views from the ends of the same walking line. The game uses the nearest district spawn. Link 127401 passes through Agargaon in the sedan even though the walk goes straight between Nabisco and Kafrul.

[BoundaryRoutes.h](Source/DhakaLife/BoundaryRoutes.h) holds the test coordinates. Only the isolated `-DhakaG58` pass uses them in the Mac game. [Boundaries.cpp](Tests/Boundaries.cpp) checks normal movement and matches nearby trees, roof decks and people at consecutive ticks. [BoundarySurvey.cpp](Tests/BoundarySurvey.cpp) finds the district crossings on every road and measures the strips on each selected side. [Returns.cpp](Tests/Returns.cpp) reproduces the G57 misses and tests nearby offsets. Its single-site omissions use fresh in-memory cities.

Build Mac Development Game and Editor in fresh output directories. For the source-only stage follow the [G56 procedure](#g56-working-river) using the signed G57 stage as the baseline. Reserve 2.5 GiB before linking the Game and signing the clone. Verify the signature, both runtime archives and both sets of cooked files. Set `DHAKA_MAC_STAGE` to the absolute path of the new stage. The commands below use Bash in Unreal. Preserve every earlier run and use fresh output directories for retries.

```sh
set -euo pipefail
out=Saved/BoundaryReview
test ! -e "$out"
mkdir "$out"
guard_space() { test "$(df -k . | awk 'END {print $4}')" -ge 2097152; }
check_run() { guard_space && "$@"; }
check_run python3 -B -m unittest discover -s Tests -p 'test_*.py'
check_run bash test-native.sh
for suite in --m1 --m4 --m5 --traffic --g1 --g10 --g16 --g17 --g44 --g{48..57}; do
    check_run bash test-native.sh "$suite"
done
for test in travel repeat streets returns-final; do
    suite=--g58
    case "$test" in
        streets) suite=--g58-survey ;;
        returns-final) suite=--g58-returns ;;
    esac
    check_run bash test-native.sh "$suite" | sed -n '/^link,/,$p' > "$out/$test.csv"
done
check_run python3 -B compare-g58.py "$out" "$out/results" --section native
check_run python3 -B capture-g15.py --output "$out/high"
check_run python3 -B capture-g15.py --profile M4 --output "$out/m4"
check_run python3 -B capture-g58.py --output "$out/lenses"
check_run python3 -B compare-g58.py "$out" "$out/results" --section cameras
check_run python3 -B capture-g1.py --shoulders --output "$out/road5"
check_run python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
check_run python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
check_run python3 -B compare-g58.py "$out" "$out/results" --section replay --prior Saved/G57
check_run python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats --repeat 2 --output "$out/profile"
```

The comparison uses the retained G57 timing and loaded raw logs plus their checked-in state hashes. It excludes only `ms` and `peak_bytes` from equality. The [G35 schedule](capture-g35.py) identifies the extra junction frame. Compare historical checkpoints by shot name. Inspect budget misses separately from state matches.

For fresh High checks run sunset, day, night and rain with `--timing-only --shoulders --profile High --condition` and the chosen weather. Switch the stage between the signed G57 and G58 builds, with G58 first in daylight. Profile the loaded pair with three workers in one [background_work](capture-g1.py) context. Check the aligned engine rows at 267, 1391, 1443 and every stall. Repeat High galleries in new folders if effects change and compare camera CSVs before interpreting the pictures.

### G57 Outer east

[Compare 17 views](../docs/g57/index.html) and [read the nine district decisions](../docs/g57/README.md). Look up from the Demra lane towards the overlapping crowns, then follow Purbachal’s Road 112 past the shops. Use `-DhakaOriginalLane` for the earlier trees and `-DhakaOriginalHorizon` for the earlier building heights. Together they restore the G56 appearance. Only `-DhakaG57 -DhakaOuterStudy` shows the other seven proposals. The last three views follow the held Beraid walk.

[OuterEast.h](Source/DhakaLife/OuterEast.h) and [World.cpp](Source/DhakaLife/World.cpp) select existing sites for rendering. [OuterEast.cpp](Tests/OuterEast.cpp) checks all eight switch combinations, the counter prompt, roof and tree draws, three walks and two drives. The [separate diagnostic paths](../docs/g57/returns.csv) include the failed Purbachal, Sadarghat and Uttara lines. Use the right pavement on 53204 from 14 m and 64203 from 8 m. Use the left on 87117 from 29 m. The opposite side at the nominal offset on Road 112 is asphalt.

Build Mac Development Game and Editor using a fresh output location. For this source-only pass follow the [G56 stage procedure](#g56-working-river) with G56 as the signed baseline. Verify both copies of the cooked files and runtime archive, the new signature and the [build hashes](../docs/g57/builds.json). Set `DHAKA_MAC_STAGE` to the absolute path to the new stage. Keep at least 2.5 GiB free before linking and signing, and 2 GiB before each run. Use fresh output folders. Run from Unreal in Bash.

```sh
set -e
out=Saved/OuterReview
test ! -e "$out"
guard_space() { test "$(df -k . | awk 'END {print $4}')" -ge 2097152; }
guard_space
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g57 --g56 --g55 --g54 --g53 --g52 --g51 --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    guard_space
    bash test-native.sh "$suite"
done
outer_view() {
    guard_space
    python3 -B capture-g57.py "$@"
}
outer_view "$out/original" --mode original
outer_view "$out/High-day" --before "$out/original/views.csv"
outer_view "$out/study" --mode study --before "$out/High-day/views.csv"
outer_view "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
outer_view "$out/High-rain" --weather rain
outer_view "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    outer_view "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done
guard_space
python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
guard_space
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            outer_view "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
```

Compare each `frames.csv` with its G56 profile, condition, load and take. Exclude only `ms` and `peak_bytes`. Repeat the comparison on rows with a nonempty `shot`. Keep every first result, startup failure and repeat. Check effects transitions in each capture log and in frames 13–32 of the first eight regional holds.

For separate High daylight and M4 sunset diagnostics run the signed G56 stage, G57 with `--original-outer`, then G57 enabled. Reverse the order for take two. Use the same timing flags with a single profile and condition per folder. For High rain run the same three builds in both orders. Collect separate `--gpu-stats` profiles off and on, both without workers and with `--cpu-workers 3`. For a continuous load comparison keep one three-worker `background_work` context from `capture-g1.py` across G56, G57 off and G57 on. Change `DHAKA_MAC_STAGE` for each binary and pass `original_outer=True` to `capture` only for the off run. Check apartment frame 267, driving frame 1391 and all stalls beyond the profile window. Keep these diagnostics separate from the 18 budget runs.

### G56 Working river

[Compare the 21 views](../docs/g56/index.html) and [read the river review](../docs/g56/README.md). From Ahsanullah Road, look for the covered fruit carts near the waiting rickshaw. Turn towards the launches and stop at the red and cream crossbar. The existing hire prompt still works. From the Keraniganj bank look for the freight hull with scaffolding alongside it. The new structures are scenery over water. They have no boarding, work or save state.

Use `-DhakaOriginalLanding` to remove the Sadarghat covers and pontoon. Use `-DhakaOriginalYard` to remove the Keraniganj hull. Together they restore the G55 appearance. Only `-DhakaG56 -DhakaRiverStudy` shows proposed covers in the remaining eleven districts. For the held Postogola route see views 19–21. [WorkingRiver.h](Source/DhakaLife/WorkingRiver.h) and [World.cpp](Source/DhakaLife/World.cpp) fit two berths and reuse the stall cover. [WorkingRiver.cpp](Tests/WorkingRiver.cpp) checks all eight switch combinations, water clearance, ferry separation, shop and hire prompts, two drives and three round trips. The [failed returns](../docs/g56/returns.csv) are separate diagnostic paths.

Build Mac Development Game and Editor. Use a new output path and preserve prior stages. For a full stage use `bash build-mac.sh --package`. For this source-only change the verified G55 stage can be cloned on APFS. Install the new Game executable into the clone, sign the app with the project's generated entitlements and run `codesign --verify --strict`. Compare both runtime archives and both sets of five cooked files with G55. Set `DHAKA_MAC_STAGE` to the new stage's absolute path. Keep the original package. [Build notes](../docs/g56/README.md#build-and-visual-checks) cover the low-space run.

Run from Unreal in Bash. Use fresh output directories, reserve 2.5 GiB before the Game link and signing, check for 2 GiB free before each run and finish all captures and tests before timing. Repeat High captures that switch effects in separate directories.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g56 --g55 --g54 --g53 --g52 --g51 --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/RiverReview
python3 -B capture-g56.py "$out/original" --mode original
python3 -B capture-g56.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g56.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g56.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g56.py "$out/High-rain" --weather rain
python3 -B capture-g56.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g56.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g56.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-river); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain "${flags[@]}" --output "$out/diag-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-river); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats "${flags[@]}" --output "$out/prof-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-river); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats "${flags[@]}" --output "$out/loaded-profile-$mode-rain/run-01"
done
```

Repeat the High rain timing diagnostic with release first and fresh `run-02` folders. Compare each standard and loaded `frames.csv` with its G55 condition, profile and take. Exclude only `ms` and `peak_bytes`. Compare the subset with nonempty `shot` separately. Keep the first result, repeats and failed launches. Local timings cover frames 13–32 of the first eight 36-frame holds. Check the log for effects changes and repeat affected comparisons in fresh folders.

For the M4 sunset comparison, run the timing command below with the G55 package, then G56 with `--original-river`, then G56 with both layers enabled. Reverse that order in separate folders for take two. Repeat the same sequence for High daylight memory with `--profile High --condition day`. For the additional loaded comparison keep three workers running across the G55, G56 off and G56 on High rain passes using one `background_work` context from `capture-g1.py`. Set `DHAKA_MAC_STAGE` for each build and pass `original_river=True` to `capture` only in the off run. Check the apartment exit at frame 267 and retain stalls outside the engine profile.

```sh
python3 -B capture-g1.py --shoulders --timing-only --profile M4 --condition sunset --output "$out/diag-release-sunset/run-01"
```

### G55 Northern approaches

[Compare the 26 views](../docs/g55/index.html) and [read the district decisions](../docs/g55/README.md). Use `-DhakaOriginalPlanting` to remove the Uttara rail and flysheets. Use `-DhakaOriginalHighway` to remove the Tongi barrier and restore the previous shops. Both together restore the G54 appearance. Only `-DhakaG55 -DhakaNorthernStudy` adds the other sixteen districts' proposed covers. The switches change rendering and carry no save state.

[Northern.h](Source/DhakaLife/Northern.h) and [World.cpp](Source/DhakaLife/World.cpp) index median sections by block and reuse the existing stall cover. The meshes use slots 654–656. Leave 200–400 for places. Keep the delivery van inside the original solid lot at all three detail levels. [Northern.cpp](Tests/Northern.cpp) checks draw bounds, the original prompts, paths with both shoulders, two sedan routes and the held walk in Azampur. The first eight views are playable scenes. Views 24–26 follow the held walk.

Build Mac Development Game and Editor. For a full stage use `bash build-mac.sh --package`. For this source-only change the verified G54 stage can be cloned on APFS. Install the new Game executable into the clone, sign the app with the project's generated entitlements and run `codesign --verify --strict`. Compare both runtime archives and both sets of five cooked files with G54. Set `DHAKA_MAC_STAGE` to the new stage's absolute path. Keep the original package. [Build notes](../docs/g55/README.md#build-and-visual-checks) cover the low-space run.

Run from Unreal in Bash. Use fresh output directories, check available space before each pass and finish all captures and tests before timing. Repeat High captures that switch effects in separate directories.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g55 --g54 --g53 --g52 --g51 --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/NorthernReview
python3 -B capture-g55.py "$out/original" --mode original
python3 -B capture-g55.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g55.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g55.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g55.py "$out/High-rain" --weather rain
python3 -B capture-g55.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g55.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g55.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-northern); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain "${flags[@]}" --output "$out/diag-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-northern); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats "${flags[@]}" --output "$out/prof-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-northern); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats "${flags[@]}" --output "$out/loaded-profile-$mode-rain/run-01"
done
```

Repeat the High rain timing diagnostic with release first and fresh `run-02` folders. Compare each standard and loaded `frames.csv` with its G54 condition, profile and take. Exclude only `ms` and `peak_bytes`. Compare the subset with nonempty `shot` separately. Keep the first result, repeats and failed launches. Local timings cover frames 13–32 of the first eight 36-frame holds. Check the log for effects changes and repeat affected comparisons in fresh folders.

For the M4 sunset comparison, run the timing command below with the G54 package, then G55 with `--original-northern`, then G55 with both layers enabled. Reverse that order in separate folders for take two. For the additional loaded comparison keep three workers running across the G54, G55 off and G55 on High rain passes. Check the apartment exit at frame 267 and retain stalls outside the engine profile.

```sh
python3 -B capture-g1.py --shoulders --timing-only --profile M4 --condition sunset --output "$out/diag-release-sunset/run-01"
```

### G54 Centre and southeast

[Compare the 24 views](../docs/g54/index.html) and [read the checks and exceptions](../docs/g54/README.md). In play, `-DhakaOriginalOffices` restores the Motijheel tower and service fronts. `-DhakaOriginalInterchange` removes the Jatrabari bay and the insert between the beams. Use both for the G53 appearance. Only the isolated `-DhakaG54 -DhakaSoutheastStudy` pass adds the proposals for the other twelve districts. Kamalapur stays unchanged in every mode. These are rendering switches with no save state.

Build Mac Development Game and Editor. Use `bash build-mac.sh --package` or set `DHAKA_MAC_STAGE` to a strictly verified signed clone of G53 with the new Game executable. Verify both copies of the city and all five cooked files against G53. Use Bash from Unreal, new output directories and a space check before each pass. Complete captures and tests before measuring performance. The native tests check the fitting rules, each level of detail, clearance, prompts and paired walks. Views 22–24 follow the held GPO Road walk.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g54 --g53 --g52 --g51 --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/SoutheastReview
python3 -B capture-g54.py "$out/original" --mode original
python3 -B capture-g54.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g54.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g54.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g54.py "$out/High-rain" --weather rain
python3 -B capture-g54.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g54.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g54.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-southeast); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain "${flags[@]}" --output "$out/diag-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-southeast); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats "${flags[@]}" --output "$out/prof-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-southeast); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats "${flags[@]}" --output "$out/loaded-profile-$mode-rain/run-01"
done
```

Repeat the High rain timing diagnostic with release first and fresh `run-02` folders. Compare each standard and loaded `frames.csv` with its G53 condition, profile and take. Exclude only `ms` and `peak_bytes`. Compare the subset with nonempty `shot` separately. Keep the first result, repeats and failed launches. Local timings cover frames 13–32 of the first eight 36-frame holds. Check the log for effects changes and repeat affected comparisons in fresh folders.

To investigate the M4 sunset driving miss, set `DHAKA_MAC_STAGE` to each verified package in turn. Run the same command with the G53 package, then G54 with `--original-southeast`, then G54 with both layers enabled. Reverse the order on the second pass. Use separate output directories for all six runs. For the extra loaded comparison, keep the same three compression workers running through G53, G54 off and G54 on. The G54 report also retains High street pairs 3 through 5, with the release first in pairs 4 and 5.

```sh
python3 -B capture-g1.py --shoulders --timing-only --profile M4 --condition sunset --output "$out/diag-release-sunset/run-01"
```

### G53 Offices, homes and lake

[Compare the 24 views](../docs/g53/index.html) and [review the evidence and exceptions](../docs/g53/README.md). In normal play, `-DhakaOriginalLobbies` removes the setbacks, recessed lobbies and compound walls in Gulshan, Banani and Gulshan 1. `-DhakaOriginalRail` restores the paint on the Hatirjheel rail. Use both for the G52 appearance. Only `-DhakaG53 -DhakaLakesideStudy` adds proposals in the remaining 13 districts. Both switches are reversible and leave saves alone.

Build Mac Development Game and Editor. Use `bash build-mac.sh --package` or set `DHAKA_MAC_STAGE` to a strictly signature-verified stage with the new Game executable and G52's unchanged city and cooked files. Run from Unreal in Bash with new output directories. Check free space before each pass. Finish the builds, tests and images before measuring performance. The native suite checks geometry, prompts, door approaches, night water visibility and paired walks. Views 22–24 follow the reserved Niketan walk.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g53 --g52 --g51 --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/LakesideReview
python3 -B capture-g53.py "$out/original" --mode original
python3 -B capture-g53.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g53.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g53.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g53.py "$out/High-rain" --weather rain
python3 -B capture-g53.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g53.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

for profile in High M4; do
    python3 -B capture-g53.py "$out/$profile-night-original" --mode original --profile "$profile" --weather night
    python3 -B capture-g53.py "$out/$profile-night" --profile "$profile" --weather night --before "$out/High-night-original/views.csv"
done
python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g53.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-lakeside); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain "${flags[@]}" --output "$out/diag-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-lakeside); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats "${flags[@]}" --output "$out/prof-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-lakeside); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats "${flags[@]}" --output "$out/loaded-profile-$mode-rain/run-01"
done
```

Repeat the High rain timing diagnostic with release first and fresh `run-02` folders. Compare each standard and loaded `frames.csv` with its G52 condition, profile and take. Exclude only `ms` and `peak_bytes`. Compare the subset with nonempty `shot` separately. Keep the first result, repeats and failed launches. Local timings cover frames 13–32 of the first eight 36-frame holds. Check the log for effects changes and repeat affected comparisons in fresh folders.

To investigate the M4 sunset driving miss, set `DHAKA_MAC_STAGE` to each verified package in turn. Run the same command with the G52 package, then G53 with `--original-lakeside`, then G53 with both layers enabled. Reverse the order on the second pass. Use separate output directories for all six runs.

```sh
python3 -B capture-g1.py --shoulders --timing-only --profile M4 --condition sunset --output "$out/diag-release-sunset/run-01"
```

### G52 Campus, retail and freight

[Compare the 24 views](../docs/g52/index.html) and [review the evidence and exceptions](../docs/g52/README.md). In play, `-DhakaOriginalShopping` removes the New Market fence, displays and browsing groups. `-DhakaOriginalFreight` removes the two Karwan Bazar loading bays. Use both for the G51 appearance. Only the isolated `-DhakaG52 -DhakaCentralStudy` pass adds the other 15 districts, including the workshop proposals. These switches have no save state.

Build Mac Development Game and Editor. Use `bash build-mac.sh --package` or set `DHAKA_MAC_STAGE` to a strictly signature-verified stage with the new Game executable and G51's unchanged city and cooked files. Run from Unreal in Bash. Use fresh output directories, check free space before each pass and finish builds, native tests and captures before timing. The central suite checks layer combinations, storefront bounds, original prompts and straight approaches. Walks cover the Nilkhet approach, both Karwan Bazar stops and the reserved Indira Road link.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g52 --g51 --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/CentralReview
python3 -B capture-g52.py "$out/original" --mode original
python3 -B capture-g52.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g52.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g52.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g52.py "$out/High-rain" --weather rain
python3 -B capture-g52.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g52.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g52.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-central); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain "${flags[@]}" --output "$out/diag-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-central); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats "${flags[@]}" --output "$out/prof-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-central); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats "${flags[@]}" --output "$out/loaded-profile-$mode-rain/run-01"
done
```

For the G52 High rain timing diagnostic repeat, run the first diagnostic loop in reverse order with fresh `run-02` folders. Compare each standard and loaded `frames.csv` with the matching G51 condition, profile and take. Exclude only `ms` and `peak_bytes`. Compare the subset with nonempty `shot` separately. Retain launch failures, first results and repeats. Use frames 13–32 of the first eight 36-frame camera holds for local timing. The eighth view is a control with the workshop absent in both modes. Inspect effects transitions before comparing High captures and repeat in fresh folders if settings differ.

### G51 Western compounds

[Compare the 19 views](../docs/g51/index.html) and [check local evidence and results](../docs/g51/README.md). In play, `-DhakaOriginalGardens` removes the Dhanmondi walls and `-DhakaOriginalTrading` removes the Mohammadpur tea shop fronts. Use both for the G50 appearance. Only the isolated `-DhakaG51 -DhakaWesternStudy` pass adds the ten other districts, including the seller and unfinished market in Bosila. These switches do not change saves, shops, traffic or pathfinding.

Build Mac Development Game and Editor. Use `bash build-mac.sh --package` or point `DHAKA_MAC_STAGE` at a strictly signature-verified stage with the new Game executable, original city and unchanged G50 cooked files. Run in Bash from Unreal with a fresh output folder. Finish compilation and image captures before timing. The western suite checks the layer combinations, occupied bounds, original prompts, approaches and both shoulders on the Adabar return.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g51 --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/WesternReview
python3 -B capture-g51.py "$out/original" --mode original
python3 -B capture-g51.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g51.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g51.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g51.py "$out/High-rain" --weather rain
python3 -B capture-g51.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g51.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

# Repeat High in new folders if effects switched during a capture.
python3 -B capture-g51.py "$out/original-repeat" --mode original --before "$out/original/views.csv"
python3 -B capture-g51.py "$out/High-day-repeat" --before "$out/original/views.csv"
python3 -B capture-g51.py "$out/study-repeat" --mode study --before "$out/original/views.csv"
python3 -B capture-g51.py "$out/High-rain-repeat" --weather rain --before "$out/High-rain/views.csv"

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g51.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-western); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain "${flags[@]}" --output "$out/diag-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-western); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats "${flags[@]}" --output "$out/prof-$mode-rain/run-01"
done
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-western); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats "${flags[@]}" --output "$out/loaded-profile-$mode-rain/run-01"
done
```

Compare each standard and loaded `frames.csv` with the matching G50 condition, profile and take. Exclude only `ms` and `peak_bytes`, then compare the subset with a nonempty `shot` separately. Keep every launch failure and completed run. Regional timing records frames 13–32 of the first eight camera holds. Check the reduced effects transitions before comparing High samples. The Bosila seller is absent on both sides of the release timing comparison.

### G50 Northwest transport

[Compare the 28 views](../docs/g50/index.html) and [read the district register](../docs/g50/README.md). In ordinary play, `-DhakaOriginalBalconies` removes the second-storey fittings and `-DhakaOriginalSpans` removes the new girder undersides. Use both for the G49 appearance. Only `-DhakaG50 -DhakaNorthwestStudy` adds the remaining proposals, including two covered stair flights and the Gabtoli yard. This mode disables saves. The ordinary map, obstacles, vehicles, destinations and fares are unchanged.

Build Mac Development Game and Editor. Package with `bash build-mac.sh --package` or set `DHAKA_MAC_STAGE` to a verified Mac stage with the G50 game binary and unchanged G49 cooked files. Run in Bash from Unreal with a new output directory. The skyline suite includes both driving directions and zoom distances. The G50 suite checks each new fitting, the eight switch combinations and both shoulders on the Shewrapara return.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g50 --g16 --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/NorthwestReview
python3 -B capture-g50.py "$out/original" --mode original
python3 -B capture-g50.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g50.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g50.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g50.py "$out/High-rain" --weather rain
python3 -B capture-g50.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g50.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g50.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
# Additional controls for the High effects change and rain memory margin
for mode in original release; do
    python3 -B capture-g50.py "$out/perf-High-$mode-3" --timing --profile High --mode "$mode" --before "$out/High-day/views.csv"
done
for mode in release original; do
    python3 -B capture-g50.py "$out/perf-High-$mode-4" --timing --profile High --mode "$mode" --before "$out/High-day/views.csv"
done
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --original-northwest --output "$out/diag-original-rain/run-01"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --output "$out/diag-release-rain/run-01"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats --original-northwest --output "$out/prof-original-rain/run-01"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --gpu-stats --output "$out/prof-release-rain/run-01"
```

Compare each timing and loaded `frames.csv` with the matching G49 take, profile and condition, excluding only `ms` and `peak_bytes`. Compare rows with a nonempty `shot` separately. The launcher's older checkpoints serve a different comparison. For a diagnostic control add `--original-northwest` to `capture-g1.py`. Keep `--gpu-stats`, screenshots and compilation separate from budget runs. Regional timing visits all 28 cameras without readback and samples frames 13–32 of the first eight holds. Compare cameras and traffic within each weather condition.

### G49 Historic core

[Compare the fronts](../docs/g49/index.html) and [check the district register](../docs/g49/README.md). The playable changes cover paired retail addresses in Shankhari Bazar, Nawabpur, Old Dhaka and Bangshal. `-DhakaOriginalLanes` disables the small displays, shutters and folding fronts. `-DhakaOriginalWorkshops` disables the deep bays. Combine both for the previous appearance. Only `-DhakaG49 -DhakaHistoricStudy` enables the remaining proposals. The switches have no save state.

Use the Mac Development game and Editor builds. The city and cooked content match G48. Package with `bash build-mac.sh --package` or point `DHAKA_MAC_STAGE` at a verified Mac stage containing the new executable. Run these commands in Bash from Unreal with a fresh output folder. The native test includes both shoulders in Wari, daylight and rain. Check the release and study separately. Keep screenshots, compilation and instrumentation outside the budget runs.

```sh
set -e
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh
for suite in --g49 --g48 --g1 --g10 --g17 --g44 --traffic; do
    bash test-native.sh "$suite"
done

out=Saved/HistoricReview
python3 -B capture-g49.py "$out/original" --mode original
python3 -B capture-g49.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g49.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g49.py "$out/M4-day" --profile M4 --before "$out/High-day/views.csv"
python3 -B capture-g49.py "$out/High-rain" --weather rain
python3 -B capture-g49.py "$out/M4-rain" --profile M4 --weather rain --before "$out/High-rain/views.csv"
for mode in original study; do
    python3 -B capture-g49.py "$out/M4-$mode" --mode "$mode" --profile M4 --before "$out/M4-day/views.csv"
done

python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g49.py "$out/perf-$profile-$mode-$take" --timing --profile "$profile" --mode "$mode" --before "$out/High-day/views.csv"
        done
    done
done
python3 -B capture-g49.py "$out/original-repeat" --mode original --before "$out/High-day/views.csv"
for mode in original release; do
    flags=()
    if [ "$mode" = original ]; then flags=(--original-historic); fi
    python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats "${flags[@]}" --output "$out/diag-$mode-rain/run-01"
done
```

Match each Road 5 `frames.csv` against the same G48 series, take, profile and condition. Compare all fields except `ms` and `peak_bytes`, both continuously and at each labelled shot. The G1 launcher's historical checkpoint messages have a different baseline. For diagnostic controls, `capture-g1.py --original-historic` disables both G49 layers. The regional profiler samples holds 1–8, frames 13–32 of 36. It visits all 24 views without screenshot readback. Compare order, camera, time, rain and traffic using `--before` only within the same weather.

### G48 Eastern homes

[Street comparisons and decisions](../docs/g48/README.md) cover the 13 assigned districts. Normal play enables the reviewed details. Launch with `-DhakaOriginalHomes` to remove G48 gates, vents, screens and lines or `-DhakaOriginalPlots` to remove weeds and stall covers. Use both for the prior appearance. `-DhakaEasternStudy` requires the isolated `-DhakaG48` camera pass. It adds the eight proposals awaiting evidence. None of these switches changes a save.

From `Unreal`, use a fresh output directory for each process. The city and cooked content are unchanged. Run `bash build-mac.sh --package` for a fresh development package or set `DHAKA_MAC_STAGE` to an existing verified Mac stage containing the G48 executable. Keep the game, Editor and test builds separate from timing.

```sh
python3 -B -m unittest discover -s Tests -p 'test_*.py'
bash test-native.sh --g48
# Other native suites used for G48
bash test-native.sh
for suite in --g1 --g10 --g17 --g44 --traffic; do bash test-native.sh "$suite" || exit 1; done

out=Saved/EasternReview
python3 -B capture-g48.py "$out/original" --mode original
python3 -B capture-g48.py "$out/High-day" --before "$out/original/views.csv"
python3 -B capture-g48.py "$out/study" --mode study --before "$out/High-day/views.csv"
python3 -B capture-g48.py "$out/High-rain" --weather rain
for weather in day rain; do
    python3 -B capture-g48.py "$out/M4-$weather" --profile M4 --weather "$weather" --before "$out/High-$weather/views.csv"
done
for mode in original study; do
    python3 -B capture-g48.py "$out/M4-$mode" --profile M4 --mode "$mode" --before "$out/M4-day/views.csv"
done
```

For G35, follow the isolated rebuild below and apply [the eastern camera patch](../docs/g48/g35-cameras.patch) inside the scratch tree immediately after the G47 profiler patch, before building. With the current capture script, run `DHAKA_MAC_STAGE="$g35_scratch/Unreal/Saved/StagedBuilds/Mac" python3 -B capture-g48.py "$out/g35" --mode g35 --before "$out/High-day/views.csv"`. Only this control uses the historical G46 preview switch. Leave the regular G46 gallery and builds in place.

The 21 cameras check position, forward direction, order, time, rain and traffic. Use `--before` only between matching weather conditions. For regional timing the profiler samples views 1–8, including the tea corner and open plot. The game still visits all 21 cameras. Road 5 uses the normal shoulder replay. Compare raw frame columns except `ms` and `peak_bytes` to the corresponding G47 take. Keep profiler runs separate from budget measurements.

```sh
python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output "$out/timing"
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output "$out/loaded"
for profile in M4 High; do
    for take in 1 2; do
        modes="original release"
        if [ "$take" = 2 ]; then modes="release original"; fi
        for mode in $modes; do
            python3 -B capture-g48.py "$out/perf-$profile-$mode-$take" --profile "$profile" --mode "$mode" --timing --before "$out/High-day/views.csv"
        done
    done
done
```

Run the loops in Bash. For diagnostic comparisons use `capture-g1.py --shoulders --timing-only --profile High --gpu-stats` with `--condition night` or `--condition rain --cpu-workers 3`. Run each first with `--original-eastern`, then without it. Repeat the comparison at `--profile M4 --condition sunset` without the profiler or extra workers, then repeat that pair in reverse order. Supply a different `--output` each time.

### G47 pilot performance

[Read the pilot measurements and rollout status](../docs/g47/README.md). Build a Mac Development package first. Set `DHAKA_MAC_STAGE` to an absolute staging directory to test a retained package. The launcher and package hash recorder use the same directory.

From `Unreal`, record the fixed pilot cameras in fresh directories. Repeat on M4 and in rain. `--geometry` records camera-frustum counts in a separate process. The CSV keeps the first frames after each camera cut and a settled window.

```sh
python3 -B capture-g47.py Saved/G47/High-day --profile High --weather day
python3 -B capture-g47.py Saved/G47/High-day-geometry --profile High --weather day --geometry
python3 -B capture-g46.py Saved/G47/High-day-visual
```

Run the release timing matrix separately from the visual gallery. The timing-only flag preserves the replay checkpoint records and measurement windows while disabling screenshot readback. Use fresh directories for repeats and GPU diagnosis.

```sh
python3 -B capture-g1.py --shoulders --timing-only --repeat 2 --output Saved/G47/release
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G47/load
python3 -B capture-g1.py --shoulders --timing-only --profile High --condition rain --cpu-workers 3 --gpu-stats --repeat 2 --output Saved/G47/load-csv
```

Use `--before` on `capture-g47.py` with a prior `report.json` from the same profile, weather and geometry mode. It checks the camera position, orientation, field of view and clock against the earlier run. The comparison records any traffic count separately. Both packages need the pilot capture and profiler hooks.

To rebuild the historical control, run these commands from the repository root. The patch adds the pilot preview and measurements to G35. The scratch tree keeps the G35 city, art sources and gameplay.

```sh
project_root="$PWD"
g35_scratch=$(mktemp -d /private/tmp/dhaka-g35-g47.XXXXXXXX)
git archive 902f86b1df0c90e0625c412a929073630c6f1226 Unreal Tools ATTRIBUTION.txt MODEL_CREDITS.md |
    tar -xf - -C "$g35_scratch"
(cd "$g35_scratch" && git apply "$project_root/docs/g47/g35-profiler.patch")
(cd "$g35_scratch/Unreal" && bash build-mac.sh)
"${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
    -project="$g35_scratch/Unreal/DhakaLife.uproject" -platform=Mac -clientconfig=Development \
    -build -cook -additionalcookeroptions=-SkipZenStore -stage -pak -package \
    -NoDebugInfo -nocompileeditor -nop4 -unattended -UbtArgs=-MaxParallelActions=3
codesign --verify --strict "$g35_scratch/Unreal/Saved/StagedBuilds/Mac/DhakaLife.app"
```

Set `DHAKA_MAC_STAGE` to `$g35_scratch/Unreal/Saved/StagedBuilds/Mac` for the G35 passes, then point it at the G47 stage and use those reports with `--before`. Keep the original G35 package hashes separate from the [instrumented rebuild record](../docs/g47/g35-rebuild.json).

### G46 street pilots

[Open the street review](../docs/g46/README.md) for the comparison sets and the player tasks. The package uses the existing city and cooked assets. The capture studies a Karwan Bazar wholesale inset during the pilot. The `--original` control uses the existing window at the same camera. The `--lettering` control restores the street and bus lettering for comparison.

Run from Unreal with fresh output directories.

```sh
python3 -B -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 -B capture-g46.py Saved/G46/review-high-day
python3 -B capture-g46.py Saved/G46/review-high-rain --weather rain
python3 -B capture-g46.py Saved/G46/review-m4-day --profile M4
python3 -B capture-g46.py Saved/G46/review-m4-rain --profile M4 --weather rain
python3 -B capture-g46.py Saved/G46/review-lettering --lettering
python3 -B capture-g46.py Saved/G46/review-original --original
python3 -B capture-g36.py Saved/G46/gate-day --only day
python3 -B capture-g36.py Saved/G46/gate-rain --only rain
```

Repeat the gate runs with `--profile M4` and fresh directories. The native `--g1` check enters Shankhari Bazar using walk and turn inputs, returns to Johnson Road on both shoulders, and tests day and rain with the normal traffic. Run the [shoulder timing and loaded rain repeat](#g43-vehicles-and-stops) separately from the gallery.

### G45 time and weather

[Compare four moments at Shital Tea House](../docs/g45/README.md). Guide shutters follow the service clock and sit behind the striped canopy. Keep enough space below the fascia to read the name after closing. The rain study keeps the ordinary crowd. Both shoulder views at Shital use the real guide prompt.

Run from Unreal with fresh output folders. The pass uses the existing city archive and cooked materials. The street contact texture softens reflections along the existing saw cuts. It leaves the painted road and water depth used by gameplay in place.

```sh
python3 -B -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh --g17
./test-native.sh --g44
./test-native.sh --g43
./test-native.sh --g40
./build-mac.sh --package
python3 -B capture-g45.py Saved/G45/high
python3 -B capture-g45.py Saved/G45/m4 --profile M4
```

The capture checks that the first five views have the same lens and verifies shop power, the visible shutter, canopy drips and the two rainy guide prompts. For timing use the [standard shoulder replay and loaded-rain repeat](#g43-vehicles-and-stops). Compare first runs and repeats with the [G44 frame, travel and timing records](../docs/g44/README.md).

### G44 street behaviour

[Watch the Dasherkandi lunch exchange](../docs/g44/index.html) and [review the measurements](../docs/g44/README.md). The [shop activity rules](Source/DhakaLife/ShopActivity.h) fit a sideways walk beside a meal counter on the existing handoff clock. The shoulder camera and nearby walkers still react to the drawn crowd. Keep the seller and buyer on their original marks throughout the shared grip. Check the display side against `drawBuilding` when moving any stock. A resting pair needs one side of an awning with both feet on paving and open space in front of every sign.

Run from Unreal with fresh output directories. Keep the G43 captures and compare the exact [travel digests](../docs/g43/travel.csv), [cast and frame digests](../docs/g43/replay.csv) and [performance](../docs/g43/performance.csv). The G44 package uses the existing city and cooked assets. A full package build is only needed when those assets or their dependencies change or no package exists. On a clean checkout use the usual Mac package workflow below.

```sh
python3 -B -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --population
./test-native.sh --traffic
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh --g17
./test-native.sh --g40
./test-native.sh --g43
./test-native.sh --g44
./build-mac.sh --package
python3 -B capture-g44.py Saved/G44/high --motion
python3 -B capture-g44.py Saved/G44/m4 --profile M4
python3 -B capture-g44.py Saved/G44/crowd --crowd
python3 -B capture-g8.py --output Saved/G44/animation
```

The [capture driver](capture-g44.py) checks both feet against their first planted positions and the box against both hand sockets. Each of the first four photos ends a 36-frame block from one continuous take. View five freezes the shared grip. The default lunch study hides passing pedestrians close to the lens. Use `--crowd` to include them. The last seven views always keep the street population. The optional daylight film needs ffmpeg and saves all 144 frames. The review edit starts at frame 22 after lighting settles.

Run timing separately. Use the [G43 timing sequence](#g43-vehicles-and-stops) from `capture-g1.py --shoulders --output` through `follow-night`, changing the output root to `Saved/G44`. Pass `--before Saved/G43/timing` on the first run for the comparison slider if the older images are available. The recorder's built-in checkpoint warnings refer to G1. Compare the G43 and G44 frame files directly, omitting only `ms` and `peak_bytes`. Check any changed sightlines against the motion hashes and preserve the first measurements alongside repeats.

### G43 vehicles and stops

[Compare the six street views](../docs/g43/index.html) before opening the [key and results](../docs/g43/README.md). The [vehicle parts](Source/DhakaLife/VehicleArt.inl) use the existing chassis transform, axle contacts and livery. Match the bus board to the nearest terminal in the boarding menu. Check both directions, a full bus, a departure and both door sweeps. The [waiting pairs](Source/DhakaLife/StreetLife.cpp) are visual. To change their layout, rerun the two-way walk checks in `--g17` across the district services. Keep existing stand locations, route nodes, stop lists and collision footprints fixed.

Run these commands from Unreal using fresh output paths. Keep the G42 directories for comparison. Add `--before Saved/G42/timing` to the standard timing command for the checkpoint slider. Compare every frame too. The shoulder camera can pull in between shots when pedestrians move behind the player. Keep the driver view and all named checkpoints fixed.

```sh
python3 -B bake.py
python3 -B -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --population
./test-native.sh --traffic
./test-native.sh --g17
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh --g40
./test-native.sh --g43
./build-mac.sh --package
python3 capture-g43.py Saved/G43/high
python3 capture-g43.py Saved/G43/m4 --profile M4
python3 capture-g8.py --output Saved/G43/animation
python3 capture-g1.py --shoulders --output Saved/G43/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G43/load
python3 capture-g1.py --shoulders --profile M4 --condition night --output Saved/G43/repeat-night
python3 capture-g1.py --shoulders --condition day --output Saved/G43/repeat
python3 capture-g1.py --shoulders --profile High --condition sunset --output Saved/G43/repeat-sunset
python3 capture-g1.py --shoulders --profile High --condition night --output Saved/G43/repeat-high-night
python3 capture-g1.py --shoulders --profile High --condition rain --output Saved/G43/repeat-high-rain
python3 capture-g1.py --shoulders --profile High --condition rain --output Saved/G43/follow-rain
python3 capture-g1.py --shoulders --profile High --condition night --output Saved/G43/follow-night
```

The [travel trace](Tests/TravelTrace.cpp) compares motion and service digests on High with the waiting pairs suppressed and present. It prints camera hashes separately. Compare against the [recorded digests](../docs/g43/travel.csv). For the original baseline, compile the same driver against G42 sources with `-DDHAKA_G42_BASELINE`, which omits only the test hook for the new waiting groups.

The [capture driver](capture-g43.py) records 25 cameras at 08:00 and 16:10. Views 12–23 keep the street population. The other views stage a chassis and its occupants on Road 5 for inspection. Check identical camera coordinates and weather across graphics profiles. Keep the gallery, seating replay and timing passes separate.

### G42 shop life and Bangla

[Try the five unlettered views](../docs/g42/index.html) before reading the [shop key and verification notes](../docs/g42/README.md). The [window generator](shopfronts.py) uses the same trade keys, solid bounds and atlas slots as G41. The shop houses in [market.py](market.py) share the kettle and draped cloth, keeping their bilingual sign bands. The guide still resolves the real shop by site and sign. No business records come from the scenery atlas.

To change a print, edit [Trades.json](Data/Art/Trades.json) without reordering the rows. From the repository root run `swift Tools/shopfronts.swift` on a Mac with Kohinoor Bangla Semibold. AppKit shapes both lines and the script checks for missing glyphs before writing the PNG. Keep the PNG in the commit. Players need no installed Bangla font. Review the atlas and the packaged signs with a Bangla reader.

Run from Unreal with fresh output directories. Use `--before Saved/G41/timing` on the first timing command when the G41 captures are available.

```sh
python3 -B bake.py
python3 -B -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --population
./test-native.sh --g17
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh --g40
./build-mac.sh --package
python3 capture-g42.py Saved/G42/high
python3 capture-g42.py Saved/G42/m4 --profile M4
python3 capture-g8.py --output Saved/G42/animation
python3 capture-g1.py --shoulders --output Saved/G42/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G42/load
python3 capture-g1.py --shoulders --profile M4 --condition night --output Saved/G42/repeat-night
python3 capture-g1.py --shoulders --condition day --output Saved/G42/repeat
python3 capture-g1.py --shoulders --profile High --condition sunset --output Saved/G42/repeat-sunset
python3 capture-g1.py --shoulders --profile High --condition night --output Saved/G42/repeat-high-night
python3 capture-g1.py --shoulders --profile High --condition rain --output Saved/G42/repeat-high-rain
```

The G42 gallery records 14 shots per pass. Compare the first five with signs hidden, then look at the same views with lettering, the oblique details, Road 5 and the two projecting signs. The clear studies omit nearby pedestrians and their accessories, keeping the actual shop exchange. The last pass adds `-DhakaShopCrowd` to show the normal foreground. The 18:40 pass uses the recorder's night flag. Only the standard shoulder route measures gameplay. Compare every field of its frame logs with G41 except `ms` and `peak_bytes`.

### G41 everyday clothes

[Review the nine provisional combinations](../docs/g41/README.md) and the [58-design inventory](../docs/g41/designs.csv). The shared [cast generator](Source/DhakaLife/Cast.h) produces two levels of detail for each original design. Nine have a second mesh named `SK_Cast_NN_Day` for adult street roles and riders at any hour. [People.cpp](Source/DhakaLife/People.cpp) chooses the mesh after the game selects the actor, design and dyes. Reused components compare the actual mesh even when the design number matches. The player, family, previews, remote players and youth groups use their existing wardrobe.

Build with `./build-mac.sh --package` from this directory. [DhakaRig](Source/DhakaRig/DhakaRig.cpp) generates both sets with `-Cast`. Update the output list in [cast-assets.sh](cast-assets.sh) when adding a new cut. The cast material embeds [the checks and prints](Cast.ush) and [hem motion](CastShape.ush). These and the original designs use the same animation graph, grip targets and cloth controls.

Use new output paths for each pass.

```sh
python3 -B -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --population
./test-native.sh --g17
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh --g40
python3 capture-g41.py Saved/G41/high
python3 capture-g41.py Saved/G41/m4 --profile M4
python3 capture-g8.py --output Saved/G41/animation
python3 capture-g1.py --shoulders --output Saved/G41/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G41/load
python3 capture-g1.py --shoulders --profile M4 --condition night --output Saved/G41/repeat-night
python3 capture-g1.py --shoulders --condition day --output Saved/G41/repeat
python3 capture-g1.py --shoulders --profile High --condition sunset --output Saved/G41/repeat-sunset
```

The gallery compares `-DhakaG41` with and without `-DhakaOriginalClothes` at 08:00 and rainy 16:10. The switch applies only to that gallery. Check the first 13 studies against the expected identities, layers, bags, stride or pedal phases and umbrella count. The last three use existing groups. Compare the native hashes with [G40](../docs/g40/cast.csv) and every column of each packaged `frames.csv` except `ms` and `peak_bytes` with the same G40 profile and condition. Add `--before Saved/G40/timing` to the standard capture for the checkpoint comparison when available.

### G40 people

[Meet the neighbours](../docs/g40/README.md). The standing and seated studies use the same saved cast designs, outfit colours and skin tones. [CastTraits.h](Source/DhakaLife/CastTraits.h) varies the face and posture of adults by identity and age. [People.cpp](Source/DhakaLife/People.cpp) resets those values on reused meshes. [Cast.ush](Cast.ush) paints the brows, whiskers, greying hair and fine creases. [CastShape.ush](CastShape.ush) adjusts the jaw, fringe, existing rims and torso in the animated head and body frames. Geometry changes fade between 224 and 112 pixels of projected standing height. The shared walk poses keep the painted cues.

Run from this directory with new output folders. The material changed, so rebuild the cooked content before taking pictures. The city archive, wardrobe meshes, skeleton, rig and save format are unchanged.

```sh
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --population
./test-native.sh --g17
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh --g40
./build-mac.sh --package
python3 capture-g40.py Saved/G40/high
python3 capture-g40.py Saved/G40/m4 --profile M4
python3 capture-g8.py --output Saved/G40/animation
python3 capture-g1.py --shoulders --output Saved/G40/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G40/load
```

Compare the eight native hashes from `--g40` with [the G39 and G40 record](../docs/g40/cast.csv). To regenerate the baseline, use this runner and [CastTrace.cpp](Tests/CastTrace.cpp) in a separate G39 checkout with the same toolchain.

The gallery runs at 08:00 in daylight and 16:10 in monsoon rain. The control pass uses `-DhakaOriginalPeople` only with `-DhakaG40`. Both passes use the same package. The recorder checks identities, seating, detail weights, forced mesh levels, cameras, weather, traffic counts and the absence of saves. The standard timed route runs separately. Compare each profile and condition against G39 using all columns of `frames.csv` except `ms` and `peak_bytes`. Compare loaded runs against High rain. Add `--before Saved/G39/release/timing` to the standard run if the earlier checkpoint images are available.

### G39 utilities and planting

[Inspect the service lines and shade on Road 5](../docs/g39/README.md). From the tiled gate, look west for the split in the line above the screened stair. Walk east through the open stretch and look for the two meters by the garden grille. Cross to Shital and look back along the street from the queue.

[Utilities.h](Source/DhakaLife/Utilities.h) fits three services to the existing pole bases and apartment faces. The stair branch starts on a vertex of the western line. [World.cpp](Source/DhakaLife/World.cpp) caches the wires and their supports as mesh 410 and the close wall details as 411. Both use the existing frontage material. Four existing tree sites change crown or species in the renderer. The underlying sites and pavement reservations stay the same.

Run from this directory with fresh output folders.

```sh
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g39.py Saved/G39/high
python3 capture-g39.py Saved/G39/m4 --profile M4
python3 capture-g1.py --shoulders --output Saved/G39/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G39/load
```

The G1 native suite checks pole connections, the splice, sag, clearance against building and tree triangles, overhead foliage and simulated tail lamp sightlines in both directions. The G39 gallery pairs 12 views at 08:00 and 16:10 with the pilot disabled and enabled in the same executable. Views 3 and 6 isolate the meter cabinets by omitting passing characters and their handheld props within 0.8 world units of the target on both art passes. The other ten views retain the crowd. The last two use the sedan windshield offset. The comparison flag `-DhakaOriginalUtilities` only applies to `-DhakaG39`.

Keep timed runs separate from the gallery and films. If a full G38 timing folder still contains its PNGs, add `--before Saved/G38/timing` to the standard run for the checkpoint report. For a complete replay comparison, match the two sets of `frames.csv` records by profile, weather and frame, excluding only `ms` and `peak_bytes`. Compare each loaded repeat against the standard High rain route.

After timing, use the G35 recorder to reproduce just the two High films with FFmpeg. Keep `motion` beside `timing` so the recorder can check the schedule. The linked clips cover the `drive` leg of each film.

```sh
python3 - <<'PY'
from pathlib import Path
import runpy

capture = runpy.run_path('capture-g35.py')
build = capture['G19']['build_id']()
for light in ('day', 'rain'):
    capture['record'](Path('Saved/G39/motion'), 'High', light, build)
PY
```

### G38 road edges

[Inspect the four Road 5 approaches](../docs/g38/README.md). From the grooved ramp outside Banasree building 1, look across the covered drain towards the gate. Turn west for the screened stair or east for the planted wall. Cross opposite the plants for Shital Tea House.

[RoadEdges.h](Source/DhakaLife/RoadEdges.h) uses the G36 gate orientation and the retained tea lot. It fits the apron between each kerb and its actual opening. The paint follows the pavement and resumes on the lower ground at the two deeper setbacks. The only raised treads sit inside the solid gate recess. These four exterior meshes use IDs 412–415. They never enter the site list, road tiles or walking resolver.

Run from this directory with fresh capture and timing folders.

```sh
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g38.py Saved/G38/high
python3 capture-g38.py Saved/G38/m4 --profile M4
python3 capture-g1.py --shoulders --output Saved/G38/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G38/load
```

The G1 native suite drives the sedan in both directions in monsoon rain. It checks the ramp slope, surface heights, walking, crossings, parking, home and shop prompts, and a bus transfer on each side. The two bus stops are test fixtures. The game timetable stays unchanged.

The gallery takes 15 views at 08:00 and 16:10 with the G38 meshes disabled and enabled. The first eight show the entrances, four use the normal shoulder camera and three focus on the shoes. The script checks the recorded cameras, clock, rain, traffic counts, display profile, package identity and save isolation. Keep screenshots separate from timing. To compare a local G37 recording, add `--before` and its timing directory to the standard run.

### G37 Old Dhaka

[Compare the lane and the approach](../docs/g37/README.md). Walk south along the west side of Johnson Road to the crossing at map coordinates (1172, 9692). Turn right, then turn back at the teal shutter. Use **C** at street zoom to change shoulders.

[world.json](Data/City/world.json) lists four reviewed links in Shankhari Bazar by their endpoints in local map metres. [market.py](market.py) reuses the same signed street groups as the Banasree entrances. A fixed `market` lot choice takes priority. On eligible double shop fronts, broad roads get shallow reveals and narrow lanes alternate shutters and folding gates on opposite sides. Cross-facing shops keep their original front. The baker records decisions under `Shankhari Bazar.market` in `Intermediate/Dhaka/districts.json`. Rebuild game and archive together. DHK6 frontage codes 13–16 select the four ground floors, with separate original shop textures on meshes 416–419. The two upper galleries replace only the first row above the lane and corner shops.

Run from this directory. Use fresh capture folders.

```sh
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g37.py Saved/G37/high
python3 capture-g37.py Saved/G37/m4 --profile M4
```

The gallery checks 14 views per pass. `Original` and `Unlettered` hide lettering, with the new treatment off and on respectively. `Market` restores the original shop lettering and `Rain` moves to a monsoon afternoon. Use `--only` with a pass name to inspect one set. The first eight cameras are fixed. The last six use the ordinary follow camera at three player positions. The script checks camera records, weather, traffic counts, shoulder separation, save isolation and package identity. Run [Road 5 timing](#g35-final-polish) separately.

### G36 apartment entrances

Choose Banasree building 1. Step outside, turn around and look for the teal steel gate by the ramp. Walk east past the pots behind the grille, then cross to Shital Tea House. [Review the route, the unlettered views and the lot choices](../docs/g36/README.md).

The Banasree district enables `apartmentStreets` in [world.json](Data/City/world.json). [entrances.py](entrances.py) groups buildings and stalls by the nearest road link and side. A lot's `entrance` can pin `tiled`, `stair`, `plaster` or `shop`. Its optional `street` selects an adjoining road for a corner or through lot. The planner keeps existing double shop bays, construction and office buildings. It records each choice in `Intermediate/Dhaka/districts.json` under `Banasree.entrances`. The low three bits of the DHK6 frontage byte keep the district style. The high bits select a gate and orientation. Zero keeps the original ground floor. Rebuild the native reader and city data together.

Run from this directory with a new output folder after packaging.

```sh
python3 -m unittest Tests.test_entrances
./test-native.sh --g1
python3 capture-g36.py Saved/G36/high
```

The gallery compares the original and fitted facades, then hides the lettering for a third pass. The walk checks daylight and monsoon with prompts off and on. Use `--only views`, `--only day` or `--only rain` for a single check. The separate `-DhakaGateWalk` input sequence adds the turn and the walk along the north pavement. The standard G1 and G19 routes keep their existing inputs.

### G35 final polish

[Compare Road 5 in motion](../docs/g35/index.html) · [Frame times](../docs/g35/performance.csv) · [Full-day checks and open issues](../docs/banasree.md#g35-final-polish)

The first occupied row now reserves space for side displays before assigning shutters. A second display uses the other finish in the district kit. The shell, entrances and traffic footprints stay fixed. [World.cpp](Source/DhakaLife/World.cpp) limits the apparent size of a tall building at the edge of a pitched view. Nearby fittings enter at 235–270 projected pixels, staggered by lot, within the same 14-unit radius.

[Stage.cpp](Source/DhakaLife/Stage.cpp) expands terrain from the water mask directly into the upload, avoiding a second 64 MiB RGBA array. Instanced draws resolve one material per batch. Patches skip runs of eight or more unchanged transforms between edits. On a drive, [StreetDetail.h](Source/DhakaLife/StreetDetail.h) looks four units ahead and picks at most one road owner for mesh and collision preparation per frame. The usual 150-tile cache handles turns and evictions.

The sun keeps two cascades on M4 and three on High. Temporary reductions leave their boundaries in place. A return to reduced effects within 180 street samples doubles the recovery window up to 480 fast frames. On High this drops the maximum rain streak candidates per cell from 173 to 90. M4 keeps 67. Shop lighting, tyre contact, the river view on High and the saved render scale retain their existing rules.

Run the following in this directory with new output folders. The comparison commands use the original G19 and G34 recordings kept locally. Skip those commands if the raw references are unavailable. The checked-in review includes the resulting films, checkpoints and package hashes.

```sh
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh --traffic
./test-native.sh --g17
./test-native.sh --m1
./test-native.sh --m5
python3 -m unittest Tests.test_bake.BakeTest.test_streetscape Tests.test_pavement Tests.test_capture Tests.test_canopy Tests.test_shopfronts
./build-mac.sh --package
python3 capture-g15.py --output Saved/G35/high
python3 capture-g15.py --profile M4 --output Saved/G35/m4
python3 capture-g1.py --shoulders --output Saved/G35/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G35/load
python3 capture-g1.py --shoulders --profile M4 --condition rain --output Saved/G35/repeat
python3 capture-g35.py Saved/G35 --timing Saved/G34/final/timing
python3 capture-g35.py Saved/G35/motion
python3 capture-g35.py Saved/G35/motion --compare Saved/G19/after
```

The recorder needs FFmpeg and the completed `timing` directory next to `motion`. It streams the replay into 960 × 600 films, retaining full-frame checkpoint JPEGs and isolated frame logs. Recording stops if the encoder falls 100 frames behind or free space drops below 128 MiB. Move the incomplete take aside before retrying. The recorder skips finished takes from the same package.

Two extra recordings show normal right-shoulder play with the HUD on in M4 daylight and High rain. The short films align the door, gate, handoff, junction, driver and turn independently. Check [the checkpoint table](../docs/g35/checkpoints.csv) for timing and camera changes across generations. Use the separate timed runs for frame pacing.

### G34 neighbourhood rollout

[Play the eight-view test](../docs/g34/index.html) · [Camera records](../docs/g34/cameras.csv) · [City and performance checks](../docs/banasree.md#g34-neighbourhood-rollout)

[Streetscape.cpp](Source/DhakaLife/Streetscape.cpp) pairs each pavement profile with a facade kit and a share of eligible buildings. The district name picks the dominant finish. A hash of the lot position selects the building and sometimes the alternate colour. The nearest district is the same one used for local trade windows. The [baker](streetscape.py) exports ten shared meshes in slots 611–620. They reuse the frontage material and instancing path. The flowers on hedges and the brass lilies on lake rails stay inside the original site bounds.

[World.cpp](Source/DhakaLife/World.cpp) attaches the pieces at the first upper floor on nearby buildings. In G34 the wall detail cutoff was 235 projected pixels and 14 street units. All visible elevations shared the same finish. Hand-fitted roof kits, minarets, scaffolds and weathered plaster keep their own detailing. Mirpur and Dhanmondi keep their front displays. At a Local guide entrance, leave the entire sloping canopy clear. A window box can move up the wall, but cloth on a fixed gallery rail must give way to the canopy.

Run these checks from this directory. Use new output folders on repeat runs.

```sh
python3 -m unittest Tests.test_bake.BakeTest.test_streetscape Tests.test_pavement Tests.test_capture Tests.test_canopy Tests.test_shopfronts
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g15.py --output Saved/G34/high-views
python3 capture-g15.py --profile M4 --output Saved/G34/m4-views
python3 capture-g1.py --shoulders --output Saved/G34/standard
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G34/stress
```

Use the [G15 cameras](#g15-neighbourhood-identity) for comparisons. Match both CSVs to the earlier package before comparing photos. The recognition test uses daylight views 1, 4, 5 and 8 and rainy views 2, 3, 6 and 7. To refresh the checked-in photos and camera table, run `python3 compare-g34.py Saved/G34/before Saved/G34/high-views Saved/G34/m4-views` with FFmpeg installed. The first folder must contain the G33 High capture from before the rebuild. The script checks the district, frame, time, weather, camera and traffic for all 16 views in each folder before exporting any photos.

Have each player try it once before opening the comparison. Record the first score and which streets they confused. The page keeps answers in the current tab only.

### G33 camera and composition

[Compare the same moment from either shoulder](../docs/g33/index.html) · [Road 5 measurements](../docs/banasree.md#g33-camera-and-composition)

Press **C** to choose a shoulder. Approach a post at an angle and turn back. The camera eases towards the centre when that gives it more room. It returns to the side you chose. [FollowCamera.cpp](Source/DhakaLife/FollowCamera.cpp) sweeps the path to the lens and starts shortening the view near the edge of a wall or a passing head. A direct hit still limits the distance immediately. [Stage.cpp](Source/DhakaLife/Stage.cpp) folds an umbrella at the lens using its actual grip and size.

Press **T** near a speaker. The view turns to put their face in the space left of the dialogue sheet. Press **Esc** and turn away to check that the walking direction and zoom still respond. Boarding, driving and walking share a short camera move. The view turns close to the player before pulling back on entry and closes the distance first on exit. The map, room changes and instant journeys do not carry the move across locations.

Run from this directory with fresh output folders. The full recording needs FFmpeg and FFprobe. Add `--condition day` to `capture-g33.py` for a four-recording check.

```sh
./test-native.sh --g1
./build-mac.sh --package
python3 capture-g33.py Saved/G33/final
python3 capture-g1.py --shoulders --output Saved/G33/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G33/load
python3 capture-g1.py --shoulders --profile High --condition rain --output Saved/G33/repeat
```

Each weather folder contains four full G19 routes. The left and right recordings hold that shoulder from the flat through the return walk. Each repeats with the normal HUD visible. The `driver` and `driver-next` labels mark the original sampling times in the playable chase view. The original G19 recorder still cuts to the windscreen. The comparison checks navigation and traffic separately from camera and visible character changes. Turning on the HUD must reproduce the same camera and draw counts at every step. Measure performance separately with the timed shoulder replay.

### G32 crowd composition

[Watch the school rush and evening adda](../docs/g32/index.html) or compare the [Road 5 timings](../docs/banasree.md#g32-crowd-composition). In Banasree, follow the two uniforms past the zebra crossing. In Old Dhaka, watch the two glasses on the left and the saucer on the right.

[StreetLife.cpp](Source/DhakaLife/StreetLife.cpp) chooses colours separately from clothing designs. Each pair keeps its fitted centre line, turn times and collision checks. The companions draw apart in rain. At tea, each friend raises a glass during a listening turn. [Animation.cpp](Source/DhakaLife/Animation.cpp) varies stride length by up to 8% for ambient walkers and groups. It passes the same length to [foot placement](Source/DhakaLife/Footwork.h). Nearby idle walkers glance aside and shift their weight. Distant walkers still use the shared poses.

Run from this directory with fresh output folders. The G17 suite includes the G32 spacing, cadence and gesture checks. The G32 capture records two six-second takes at 20 frames per second with the simulation running at normal speed. It requires FFmpeg. The G17 gallery repeats the older fixed views in dry weather and rain.

```sh
./test-native.sh --g17
./test-native.sh --g1
python3 -m unittest Tests.test_capture
./build-mac.sh --package
python3 capture-g32.py --output Saved/G32/High
python3 capture-g17.py --output Saved/G32/after
python3 capture-g1.py --shoulders --before Saved/G31/timing --output Saved/G32/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G32/load
```

Omit `--before Saved/G31/timing` if the earlier captures are unavailable. The inspection cameras are separate from the timed shoulder replay.

### G31 interiors and night

[Watch the night walk and compare closing time](../docs/g31/index.html) · [Road 5 results](../docs/banasree.md#g31-interiors-and-night)

Walk down the apartment stairs after dark and enter Shital Tea House. Look for a cool strip of light below each window and a warm patch halfway down the stairs. At the counter, follow the cup and the clerk’s face. Step outside and check the paving and passing traffic as your eyes adjust.

[Atmosphere.h](Source/DhakaLife/Atmosphere.h) derives the shop lights from the city clock. The shades, signs, display lights and pavement share an eight-minute fade after service ends. A small amount of light stays on at the entrance. Opening, prayer breaks, iftar and later festival hours follow the same calendar as the shop prompts. A change of time or a reconnect requires no saved lighting state.

[DhakaMode.cpp](Source/DhakaLife/DhakaMode.cpp) reuses the street spotlights indoors. Only the nearest outdoor lights cast local shadows. The camera adjusts exposure by up to 0.34 stops in an open shop and 0.12 in a powered flat. It responds to the doorway, independently of passing headlights. [Materials.py](Materials.py) paints the distant skyline on interior glass. [Exterior.ush](Exterior.ush) dims trade displays separately from street lamps.

Run from this directory with new output folders. The G31 gallery checks two fixed camera positions at 21:50, 21:55 and 21:59, then visits four districts. The shoulder replay covers the actual transaction, exit and drive. Omit `--before Saved/G30/timing` if the previous captures are unavailable.

```sh
./test-native.sh --g1
./test-native.sh
python3 -m unittest discover -s Tests -p 'test_capture.py'
./build-mac.sh --package
python3 capture-g31.py --output Saved/G31/High
python3 capture-g31.py --profile M4 --output Saved/G31/M4
python3 capture-g7.py --output Saved/G31/rooms
python3 capture-g1.py --shoulders --before Saved/G30/timing --output Saved/G31/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G31/load
python3 capture-g19.py Saved/G31/motion --condition night
```

### G30 monsoon and water

[Compare the same rain on High and M4](../docs/g30/index.html). At Shital Tea House, look for the drips at the low points of the outer scallops. Follow one down to the paving. Each footfall leaves an expanding ring behind the shoe. Drive through a low spot and reverse to see the spray change direction. The wheels leave short wakes that widen with speed and depth.

[Monsoon.h](Source/DhakaLife/Monsoon.h) uses the same runoff rate as the drain sound. A gust carries each stream away from its outlet. The landing samples the actual ground height and street depth. [StreetContact.h](Source/DhakaLife/StreetContact.h) stores shadows and surface disturbances in separate channels of the same 512 × 512 texture. The local effects use the existing precipitation mesh and expire without changing the save or the shared city.

[Water.ush](Water.ush) supplies wind chop and rain rings to both [M_Road](Road.ush) and [M_Exterior](Exterior.ush). The lake retains a sky reflection when the mirror is off. On the street, look for a fine ochre edge where depth reaches the existing 12 cm flood threshold. A dark blue wash marks the deeper side. Kerbs, ironwork, crossing paint and lane stripes take less reflection. The colour and ripple cues work without a second camera.

Run from this directory with fresh output folders. Capture the G18 gallery before rebuilding to compare Old Dhaka, Gulshan, Hatirjheel and the Banasree gutter with the previous package.

```sh
python3 capture-g18.py --output Saved/G30/before
./test-native.sh
./test-native.sh --g1
./build-mac.sh --package
python3 capture-g30.py --output Saved/G30/High
python3 capture-g30.py --profile M4 --output Saved/G30/M4
python3 capture-g1.py --shoulders --before Saved/G29/timing --output Saved/G30/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G30/load
python3 capture-g19.py Saved/G30/motion --condition rain
```

Omit `--before Saved/G29/timing` if those timing records are unavailable. Each inspection gallery checks camera poses, time of day, weather, traffic, dry surfaces, flooding on Zindabahar Lane and flowing outlets near Road 5. The timing runs use the normal cameras. See the [Road 5 measurements](../docs/banasree.md#g30-monsoon-and-water) for the separate walking and driving results.

### G29 vehicles

[Compare the two builds](../docs/g29/index.html) or [review the survey weights and measurements](../docs/banasree.md#g29-vehicles). [Fleet.h](Source/DhakaLife/Fleet.h) maps a stable route seed to a vehicle class using Dhaka screen line counts. The bus cutoff stays at 400 map metres. Assigned school pickups, hired rides and scheduled services keep their own selection rules.

Both cycle bodies use model 21 for motion. [World.cpp](Source/DhakaLife/World.cpp) selects the painting by route or commuter. [models.py](models.py) bakes the river body as 622 with separate animated axles nearby and 623 as one mesh at distance. Both paintings use the same seat and wheel pivots. [Stage.cpp](Source/DhakaLife/Stage.cpp) shares the contact shadows. See the [Blender rebuild steps](../Tools/Blender/README.md#regenerating-the-shared-trees-and-traffic) for the source assets.

Run from `Unreal` with fresh capture folders. The traffic test checks both sides of the route cutoff, the citywide sample, passenger placement, steering, lights and the view through the sedan windscreen. The G5 preview holds the viewing angles fixed. The G1 drive encounters different traffic from G28, so compare G1 timings separately.

```sh
./test-native.sh --traffic
./test-native.sh --g1
./test-native.sh --g10
./test-native.sh
./build-mac.sh --package
python3 capture-g5.py --output Saved/G29/fleet
python3 capture-g14.py --output Saved/G29/pass
python3 capture-g8.py --motion --output Saved/G29/ride
python3 capture-g1.py --shoulders --output Saved/G29/timing
python3 capture-g1.py --shoulders --condition rain --output Saved/G29/repeat
```

### G28 acting and movement

[Compare G27 and G28](../docs/g28/index.html) at normal speed or step through the two clips together. Jump to **Shared grip** to see the palms under the saucer. At **Dinner**, follow the raised hand, then the other diner's brows and nod. The clips are silent. Both diners use the same conversation clock. Recorded neighbour dialogue still uses the audio playhead.

[Footwork.h](Source/DhakaLife/Footwork.h) tracks ankle position and orientation through a walk. A start lifts one foot from rest. A stop finishes the free foot first, and an in-place turn moves one shoe at a time. [People.cpp](Source/DhakaLife/People.cpp) traces under each target and passes the floor and normal to the [animation graph](Source/DhakaLife/DhakaAnim.cpp). The graph fits the hips and knees to those targets. The correction fades with projected character size and gives way to the stair, running and boarding poses. The simulation still owns travel and facing.

[Animation.cpp](Source/DhakaLife/Animation.cpp) times the glance, brow lift, open hand and weight shift around the speaker’s accent. The listener responds later and keeps their mouth still. Paired standing conversations start from the idle clip so a looping arm gesture cannot interrupt the reply. At the counter, the left hand can move while the right hand follows the existing serving target. A seated speaker gestures from the lap while the pelvis stays on the seat.

Run from this directory with new capture folders. The [G8 replay](#g8-animation) now also checks consecutive level-ground contacts and both dinner turns. It writes the facial controls and evaluated wrist heights to `dinner.csv`. Omit `--before Saved/G27/timing` if the earlier timing files are unavailable.

```sh
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
python3 -m unittest Tests.test_capture
./build-mac.sh --package
python3 capture-g8.py --motion --output Saved/G28/after8
python3 capture-g8.py --profile M4 --output Saved/G28/m4
python3 capture-g15.py --output Saved/G28/districts
python3 capture-g19.py Saved/G28/motion --condition day
python3 capture-g1.py --shoulders --before Saved/G27/timing --output Saved/G28/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G28/load
```

### G27 clothing

[Compare the wardrobe](../docs/g27/index.html), [watch the turn and gust](../docs/g27/turn.mp4) or [follow the stairs, tea exchange and rickshaw](../docs/g27/motion.mp4). See [Road 5 checks](../docs/banasree.md#g27-clothing).

[Cast.h](Source/DhakaLife/Cast.h) builds the garment layers on the G26 skeleton at both detail levels. The saree wraps both legs down to the ankles. The middle pleats blend left and right calf and thigh weights at the knee. Each panjabi has a raised button stand, and the short shirts have a pocket. The free end of the shoulder cloth stops above the hip. The wardrobe still uses the same 58 designs, hair colours and dye pairs.

[Cast.ush](Cast.ush) reads the finish and style from UV0. Closed shapes use the standing position for the print. On open panels UV1 runs from one edge to the other and along the length of the cloth. Keep the edges at U 0 and 1 when editing the pallu or scarf. [CastShape.ush](CastShape.ush) uses the body axis for cloth and the head axis for hair. [CastPose.h](Source/DhakaLife/CastPose.h) damps the cloth on stairs and when soaked, and pins it in seated, pedalling and sleeping poses. The nearby mesh responds to wind and stride. Distant walkers still share poses.

Run these checks from the Unreal directory with new output folders. The optional `--saree` replay replaces the player mesh in the preview while keeping the same actor and camera. [Watch the second pass](../docs/g27/saree.mp4). The turn preview holds the back view while the wind rises and falls. FFmpeg encodes the 120 frames at 20 fps. Omit `--before Saved/G26/timing` on a fresh checkout.

```sh
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g3.py --output Saved/G27/after
python3 capture-g27.py Saved/G27/turn
python3 capture-g8.py --motion --output Saved/G27/after8
python3 capture-g8.py --motion --saree --output Saved/G27/saree
python3 capture-g15.py --output Saved/G27/districts
python3 capture-g19.py Saved/G27/motion --condition day
python3 capture-g1.py --shoulders --before Saved/G26/timing --output Saved/G27/timing
```

### G26 characters and rig

[Compare the faces and hands](../docs/g26/index.html) or [watch the saucer change hands](../docs/g26/motion.mp4). The [Road 5 notes](../docs/banasree.md#g26-characters-and-rig) cover pose checks and frame times.

[Cast.h](Source/DhakaLife/Cast.h) builds both meshes for each of the 58 designs. The low three bits of the face tag select the original features. Higher bits pick the face shape in [Cast.ush](Cast.ush) and [CastPortrait.h](Source/DhakaLife/CastPortrait.h). UV1 follows the hair and fingers. The skeletal meshes regenerate with the Mac build. The shared skeleton, animation graph, wardrobe indices and save format stay the same.

[CastPose.h](Source/DhakaLife/CastPose.h) sets the two brows, cheek compression, jaw, five finger curls and spread. [People.cpp](Source/DhakaLife/People.cpp) samples head and wrist axes after IK. [CastShape.ush](CastShape.ush) uses those axes for vertex displacement. To adjust the phone grip, tune the finger values in the pose. Keep the wrist target and phone placement together. Serving and wiping use the open hand.

Players keep full controls. For the nearby cast, detail fades in from 112 to 224 pixels of projected standing height. The distant walk and idle cache still uses 384 poses. The G26 preview approaches one resident in four steps, then holds the same close camera and expression for the distant and detailed meshes. The G3 preview covers the whole wardrobe and the G8 replay checks the moving hands, stairs and passenger.

Run from this directory with fresh output folders. Capture the first two galleries on the previous package. Omit `--before Saved/G25/timing` if those measurements are unavailable.

```sh
python3 capture-g3.py --output Saved/G26/before
python3 capture-g8.py --output Saved/G26/before8
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g26.py Saved/G26/resident
python3 capture-g3.py --output Saved/G26/after
python3 capture-g8.py --motion --output Saved/G26/after8
python3 capture-g15.py --output Saved/G26/districts
python3 capture-g19.py Saved/G26/motion --condition day
python3 capture-g1.py --shoulders --before Saved/G25/timing --output Saved/G26/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G26/load
```

### G25 street surfaces

[Compare G24 and G25](../docs/g25/index.html) at the crossing, drain and shop entrances in daylight and rain. [Watch the drive](../docs/g25/day.mp4) for the changing road finish beneath the sedan. The [Road 5 notes](../docs/banasree.md#g25-street-surfaces) cover contact, clearance and performance.

[Road.ush](Road.ush) uses the existing noise texture for grit, chips and cracks. Each link seeds its own patches. Paving varies by course, block and district. Slab tilt affects the shading only. [Navigation.cpp](Source/DhakaLife/Navigation.cpp) supplies signed half-width in UV1.y on vertical faces so the kerb paint wraps around each edge. Horizontal surfaces retain their original length and width coordinates. The shader shares the 3.37 spacing and side offset with `fitDrains` in [Streetscape.cpp](Source/DhakaLife/Streetscape.cpp). Road 5 also has two hand-placed runs of lids.

[streetscape.py](streetscape.py) adds a crate beneath the cart handles and a trowel on the cement sacks. [shopfronts.py](shopfronts.py) fits deliveries, spare tubes and tools under the display sill. Keep these within the original mesh bounds because the lot fitter measures them before placing neighbouring shops. Notices reuse the Bangla atlas.

Run from this directory. Take the first set on the previous staged build before packaging. Use fresh output folders. Omit `--before Saved/G24/timing` when the earlier timing runs are unavailable.

```sh
python3 capture-g25.py Saved/G25/before
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --traffic
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g25.py Saved/G25/after
python3 capture-g15.py --output Saved/G25/districts
python3 capture-g19.py Saved/G25/motion --condition day
python3 capture-g1.py --shoulders --before Saved/G24/timing --output Saved/G25/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G25/load
```

### G24 architecture

[Compare the facades](../docs/g24/index.html) at the G11 building cameras and G13 shop entrances. The [Road 5 comparison](../docs/g24/day.mp4) follows the walker past the downpipe, then the car between the balconies. See the [packaged results](../docs/banasree.md#g24-architecture).

[buildings.py](buildings.py) identifies the Blender stone and steel swatches before the district repaint. [Exterior.ush](Exterior.ush) uses finish 83 for concrete, 84 for shop shutters and 85 for enamelled steel. Plaster, brick and glazing keep 72, 76 and 78. Preserve the tag on all corners of each triangle. [shopfronts.py](shopfronts.py) maps each shutter and its folded lips to U from −4 to −3 and V from the pull at 0 to the lintel at 1. Printed panels keep their positive atlas coordinates.

[Exterior.py](Exterior.py) transforms the origin of each floor instance to world space to seed its rooms. The integer part of a pane’s V selects the bay within that floor. Keep the same bay order across detail levels. The surface receives the unscaled mesh position in centimetres. In Unreal, X runs into the lot, Y across it and Z up. If the Blender kit changes, check the return pipe at depth 5.87 and the 0.22-high step against the shader and [bake tests](Tests/test_bake.py).

Run from this directory with new output folders. Check the editor and cook logs for shader failures because the Mac package can build with a fallback material. For a timed comparison, add `--before Saved/G23/timing` to the first `capture-g1.py` command if that folder is available.

```sh
python3 -m unittest discover -s Tests -p 'test_*.py'
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g24.py Saved/G24/after
python3 capture-g15.py --output Saved/G24/districts
python3 capture-g19.py Saved/G24/motion --condition day
python3 capture-g1.py --shoulders --output Saved/G24/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --repeat 2 --output Saved/G24/load
```

### G23 vegetation

Ten species share two collision footprints. [Streetscape.cpp](Source/DhakaLife/Streetscape.cpp) chooses trees by planted position and district. The three Road 5 trees framing the tea shop and junction and the Gulshan krishnachura in the G18 study keep their species. The map, save format and planted positions are unchanged.

Use the [Blender regeneration commands](../Tools/Blender/README.md#regenerating-the-shared-trees-and-traffic) after editing branches or leaves. Preserve the mesh IDs in `TreeMeshes` and [models.py](models.py). The new broadleaf meshes occupy 600–608. Models 609 and 610 are instanced ground patches. They sit on paving or terrain, with a lateral adjustment at kerbs. The weather material inputs drive the branches, free tips and grass through one wave in world space. The cutout used for the colour pass also casts the moving shadows.

The chase camera used to hide an entire tree when its crown overlapped the car in plan view. [World.cpp](Source/DhakaLife/World.cpp) keeps trees in the driving scene. [WeatherRender.cpp](Source/DhakaLife/WeatherRender.cpp) supplies the distance along the view to the car in centimetres. [Exterior.py](Exterior.py) fades the foreground with a fixed screen pattern as the car passes under a branch. The shadow pass keeps the full tree. Check the flowering tree above the awning near 01:23 in the full daylight recording.

Run these checks from this directory with fresh capture folders. Compare the Gulshan view in `air/day/G18-05.png` with the [old crown](../docs/g18-05.jpg). In the nursery gallery, check the trunk base, then the leaf tips and the shadow on the ground one second later. For the walking camera, use the [G19 recorder](#g19-banasree-showcase) and the [packaged results](../docs/banasree.md#g23-vegetation).

```sh
python3 -m unittest Tests.test_canopy Tests.test_bake.BakeTest.test_workshop
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g6.py --output Saved/G23/nursery
python3 capture-g18.py --output Saved/G23/air
python3 capture-g15.py --output Saved/G23/districts
python3 capture-g10.py --profile M4 --output Saved/G23/counters
python3 capture-g1.py --shoulders --output Saved/G23/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --output Saved/G23/load
python3 capture-g19.py Saved/G23/motion
python3 capture-g19.py Saved/G23/motion --condition day --left
python3 capture-g19.py Saved/G23/motion --condition rain-evening
```

### G22 sky and distance

[CloudBanks.py](CloudBanks.py) draws a repeatable 360° strip of rounded cloud towers, broken bases and thin streaks. The red channel controls the outline, green carries broad light and shade, and blue picks out the upper edges. [WeatherMaterials.py](WeatherMaterials.py) imports it as `T_CloudBanks` and embeds [Sky.ush](Sky.ush) in `M_WeatherClouds`. The Mac build and editor launcher check both assets for stale inputs.

[WeatherRender.cpp](Source/DhakaLife/WeatherRender.cpp) centres a single unlit shell on the outdoor camera. The shader reads the view direction, samples the strip at two heights and drift rates, and uses the existing road noise for the changing cloud cover. The sun follows the same direction as the street shadows. Unreal’s sky atmosphere still supplies the skylight. The shell stays out of interiors and the overhead map.

[Atmosphere.h](Source/DhakaLife/Atmosphere.h) derives the exponential height fog tint from the horizon, cooling the light scattered over distant blocks. The first 23–39 map metres stay clear, depending on humidity and winter fog. [Banasree.cpp](Tests/Banasree.cpp) checks the remaining contrast on level sightlines at 20, 100 and 300 map metres. These are model checks. Inspect the [captured views](../docs/art-direction.md#g22-sky-and-distance) for the combined effect of lighting, materials and fog.

Run from this directory with fresh capture paths.

```sh
python3 -m unittest discover -s Tests
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g22.py --output Saved/G22/after
python3 capture-g22.py --profile M4 --output Saved/G22/m4
python3 capture-g15.py --output Saved/G22/districts
python3 capture-g10.py --profile M4 --output Saved/G22/counters
python3 capture-g19.py Saved/G22/motion --condition sunset
python3 capture-g1.py --shoulders --output Saved/G22/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --output Saved/G22/load
```

Open each G22 gallery’s `index.html`. The two inspection cameras hold their poses at 06:40, 12:00, 18:18 and 22:30. Each monsoon shot uses a different calendar date at the same local time. The capture checks camera coordinates, traffic presence, clock, rain and save isolation. Use the [Road 5 results](../docs/banasree.md#g22-sky-and-distance) for the continuous route with the playable cameras.

### G21 lighting and shadows

The outdoor camera uses solar elevation and the current cloud, rain and fog from [Atmosphere.h](Source/DhakaLife/Atmosphere.h). [DhakaMode.cpp](Source/DhakaLife/DhakaMode.cpp) warms direct light, cools the sky fill and lifts the character light at twilight. [WeatherRender.cpp](Source/DhakaLife/WeatherRender.cpp) grades highlights and shadows separately over the seasonal colour. The flat, wardrobe and overhead map keep neutral gains for those two ranges.

Reflected light at the pavement is an approximation. [Stage.cpp](Source/DhakaLife/Stage.cpp) samples each facade atlas once, either side of the doorway and below the sign. Shop fixtures mix this wall colour with sunlight according to the wall's orientation and the weather. The contribution fades with the fixture and adds no specular highlight. The existing twelve outdoor light slots and two or four shadow slots still apply.

[StreetContact.h](Source/DhakaLife/StreetContact.h) draws soft edges around a smaller dark patch under each shoe and tyre. The ankle height above the local surface controls the fade during a stride. The wheel patches follow the axle centres even when the body pitches under braking. At the counter, the character materials receive the final saucer position and radius in world centimetres. They darken the fingers closest to the foot of the dish. The stage clears that parameter when the exchange ends or another character reuses the mesh.

Use a fresh output directory. The extra `noon` showcase starts in the flat at 11:12 and checks the gate and the handoff within two minutes of midday. The original `day` run remains a morning walk. Compare `sunset` with the [G19 recording](../docs/banasree.md#g19-banasree-showcase) and check the [G21 views](../docs/art-direction.md#g21-lighting-and-shadows) from both shoulders.

```sh
./test-native.sh --g1
./build-mac.sh --package
for hour in noon sunset; do
    python3 capture-g19.py Saved/G21/after --condition "$hour"
    python3 capture-g19.py Saved/G21/after --condition "$hour" --left
done
python3 capture-g19.py Saved/G21/after --condition rain-evening
python3 capture-g8.py --profile High --output Saved/G21/grip
python3 capture-g10.py --profile M4 --output Saved/G21/counters
python3 capture-g15.py --profile High --output Saved/G21/districts
python3 capture-g1.py --shoulders --output Saved/G21/timing
python3 capture-g1.py --shoulders --profile High --condition rain --cpu-workers 3 --output Saved/G21/load
```

### Shoulder camera playtest

Run `python3 capture-g1.py --shoulders` for the same route under `Saved/G2`. Add `--condition day` for a shorter comparison. For a visible run use `./PlayPackaged.command -DhakaG1=day -DhakaProfile=M4 -DhakaShoulders`. The replay selects the right shoulder at home and the left on leaving the tea shop. It keeps the playable view during the outdoor handoff and adds a close-up of the player, the apartment doorway and the stairs. The driving views are unchanged. For the nine shared shots, `baseline_changes` in `summary.json` lists differences from G1 in timing, weather, traffic, character count and display geometry. It checks camera position and orientation on the drive only.

[FollowCamera.cpp](Source/DhakaLife/FollowCamera.cpp) checks the path from the player's upper body to the lens. Indoors it checks the apartment or shop mesh and the blocks used to draw the hall. Outdoors it checks the street footprints, vehicles, nearby characters and the Local guide awnings and lanterns. A blocked camera moves in immediately and eases back when there is room. At very short distances the player model drops out of view. Sitting at a restaurant table moves the camera to the aisle so you can see both place settings. Starting an apartment activity uses the wider room camera.

In solo play, stop close to a busy tea counter or kitchen and face the exchange at street zoom. On a landscape display the camera moves beside your chosen shoulder and turns inward to frame both people. Press **C** to check the opposite side. Walk away or turn around to restore the usual framing. The camera leaves your movement direction and interaction target alone.

To check an art change, keep a complete capture from the earlier build. Run `python3 capture-g1.py --shoulders --before Saved/G2/earlier` with the path to that folder. The viewer opens on the High close-up. Switch to M4 to see the same change at 75% resolution, or select **M4 vs High** to compare the new build's profiles. The report checks the earlier images, camera and simulation data before linking the original files. Keep both directories in their relative locations.

For a quick wardrobe check, run `./PlayPackaged.command -DhakaPortraits -DhakaProfile=High -ResX=1440 -ResY=900 -RenderOffscreen -unattended -nosound`. The game takes eight stills in the flat and exits without loading or writing a household. Look for `Saved/Portrait-00-original.png` through `Saved/Portrait-03-teal.png` in the game's Mac container. Each pair shows the original outfit and the teal dye with cream trim. Add `-DhakaG1=night` to check the same looks under the kitchen lights. A repeat replaces the eight stills.

### G10 citywide polish

Run these checks from this directory. Let the native tests finish before timing Road 5.

```sh
./test-native.sh
./test-native.sh --g1
./test-native.sh --g10
./build-mac.sh --package
python3 capture-g10.py --profile M4
python3 capture-g10.py --profile M4 --opposite
python3 capture-g10.py --profile High
python3 capture-g10.py --profile High --opposite
python3 capture-g1.py --shoulders
python3 capture-g1.py --shoulders --cpu-workers 3
```

Open the printed `index.html` under `Saved/G10`. The standard gallery visits all 150 tea counters at 08:00 and all 150 kitchens at 13:30 in separate game launches at 1440 × 900 with the HUD visible. The [camera](Source/DhakaLife/GuidePreview.h) backs away from the handoff using walking collision and tries a diagonal approach in narrow lanes. The pins still mark the doors. The gallery uses the district that recommended each shop, even when it stands across a boundary.

The `--opposite` run repeats all 150 tea views from the other shoulder. Compare [Armanitola and Postogola](../docs/art-direction.md#g10-in-the-game) with the same shots in the standard gallery. Check both faces and the cup, compare stripes with the phone guide and look for low lanterns. The [camera records](../docs/g10-counters.csv) include time, rain, local traffic and number of shop characters drawn. The capture fails if either character is missing. A count of two alone cannot rule out an obstructed view.

The native suite checks all three detail levels for every planted tree and building. It approaches each door from both sides, checks the canopy at a distance and projects both faces into the frame. It also reopens solo and household saves in fresh game instances. The `--g1` suite adds short walking and driving samples in Banasree, Old Dhaka, Gulshan and Hatirjheel in dry weather and monsoon rain. Each sample starts at the district pin or a nearby kerb. See the [Road 5 results](../docs/banasree.md#g10-citywide-polish) for the continuous 200-metre route.

The [full-day test](Tests/Day.cpp) runs with `--g10`. It starts a separate character in Adabar, declines an invitation and checks the contact that evening. It then plays from 08:00 in Banasree to 06:00 the following morning on two dates, saving to a temporary file and loading it into a new game each time. It uses the native game loop, walking and driving controls, menu choices and the restaurant's wait action. Only the packaged captures exercise Metal. See the [trip log](../docs/banasree.md#ordinary-day).

The last two commands generate separate reports under `Saved/G2`. The first measures Road 5 without added load. The second keeps three threads compressing the first 256 KiB of the local city archive in memory through all eight launches. The threads stop when the run finishes or fails. Check `background.json` for completed work per thread and each run's `load.json` for the estimated share of total CPU capacity used outside the game. Keep the first folder to compare with `--before`.

### G9 interface

Build and review the [interface gallery](../docs/art-direction.md#g9-in-the-game) from this directory.

```sh
./test-native.sh
./build-mac.sh --package
python3 capture-g9.py --profile M4
python3 capture-g9.py --profile High
```

Open each printed `index.html` under `Saved/G9`. The four replays use isolated save directories and collect 32 views at 1440 × 900. Compare the home pin with the selected neighbourhood. Check the English and Bangla headings, the stock and price at the counter, and the time and cash on the street. Follow the two grocery purchases into the bag and back to the stove. These views keep the HUD visible. The [Road 5 replay](#road-5-graphics-baseline) hides it.

The native suite checks the placement of all 150 home pins. It clicks the nine app icons, opens a full six-slot bag and checks hit areas and label bounds at 1180 × 700, 1280 × 720, 1440 × 900 and 2880 × 1800. To edit the art, run `swift Tools/interface.swift` from the repository root after updating [the drawing code](../Tools/interface.swift). Keep tile order aligned with [InterfaceArt.h](Source/DhakaLife/InterfaceArt.h). The generated [PNG](Data/Art/Interface.png) ships with the game through `prepare.py`.

### G8 animation

From this directory, run `./build-mac.sh --package`, then `python3 capture-g8.py --profile M4` and `python3 capture-g8.py --profile High --motion`. Each run creates a gallery and game log under `Saved/G8`. The motion option also keeps 230 frames and makes an 11-second clip when FFmpeg with libx264 is installed. To watch live, run `./PlayPackaged.command -DhakaG8 -DhakaProfile=M4`. The replay uses a fresh game and exits without writing a save.

The replay follows the Road 5 inputs from the apartment to Shital Tea House. An inspection camera cuts away the lift and near stair rail so both shoes are visible, then replaces the player for a close look at the exchange. Watch the heel clear each step and the seller turn a palm up under the flowered saucer. The replay then places the player on a hired cycle crossing the junction and at the left table for dinner. Watch who speaks first, when the listener smiles and how the pair swap roles.

The [gallery](../docs/art-direction.md#g8-in-the-game) shows six frames from the replay. The [log](../docs/banasree.md#g8-animation) measures the pelvis through a level stride, checks each planted shoe against the drawn tread, compares both hands with the serving position and checks the seated pose for 40 frames. The native tests also cover ascent, diagonal steps, the lift, boarding from either side and both turns of the dinner conversation.

### G7 interiors and food

The [apartment](Source/DhakaLife/Apartment.h) and [11 shop layouts](Source/DhakaLife/Interiors.cpp) share rounded edges, painted flowers and the city palette. Each room is built on first use. The three apartment palettes and four upgrades still select the same 48 furnishing combinations. The stage keeps each room’s vertices and triangles for shoulder camera collision after uploading its artwork.

The [Blender guide](../Tools/Blender/README.md#food-and-tableware) covers the tea set, groceries and dishes. [Food.cpp](Source/DhakaLife/Food.cpp) matches them to the existing catalogue and recipes. Watch the display change as a dish sells out, compare the two plates after splitting dinner, then stand up to clear your place. At home, stored rice and milk appear on the kitchen counter. Start cooking to see the dish there.

Saving while seated stores the product key with the room and table. This keeps the plate separate from later takeaway purchases. A seat with no recorded dish starts with a cup.

To repeat the [visual review](../docs/art-direction.md#g7-in-the-game), run these commands from this directory.

```sh
./test-native.sh
./test-native.sh --g1
./build-mac.sh --package
python3 capture-g7.py --profile High
python3 capture-g7.py --profile M4
```

Each gallery under `Saved/G7` has 21 room views, three tabletop studies and eight frames from the food playtest. The room sequence stages the same visits at 09:15 and 19:00. It checks the camera records, stove, counter and market prompts and the left seat at dinner. The tabletop studies arrange the dishes for comparison. The food playtest uses the order, shopping and pantry menus. All captures use temporary save directories.

### G6 streets and weather

See the [G6 screenshots](../docs/art-direction.md#g6-in-the-game) and [Road 5 results](../docs/banasree.md#g6-streets-and-weather). To repeat the visual checks from this directory, rebuild the Mac game and capture 54 views on each graphics profile.

```sh
./build-mac.sh --package
python3 capture-g6.py --profile High
python3 capture-g6.py --profile M4
```

Open the printed `index.html` under `Saved/G6`. Each run uses isolated game directories. The first six shots show the pavement kit at actual street sites. The next 16 isolate the ten tree species and a close view of the grass and fallen flowers on the terrain plane. Compare each pair one second apart for movement at the crown and frond tips. The weather sequence checks fair skies, monsoon rain, lightning and fog with the HUD visible. The 28 district views include the Gulshan and Old Dhaka pavements and the banks of Hatirjheel. Compare `District.csv` with the [G4 camera records](../docs/g4-districts.csv).

The [road material](Road.ush) uses street width and the drainage seed from the same road mesh as before. A wet film darkens the paving. Shallow pools have light rims and rings when it rains. The darker flood colour follows [the simulation's depth calculation](Source/DhakaLife/Weather.cpp), including the rise at a kerb. Paint and kerbs retain contrast through standing water. [WeatherRender.cpp](Source/DhakaLife/WeatherRender.cpp) samples the surface at impact and spreads the droplets farther in deeper water. The effect shares the existing rain and tyre spray budget.

For timings, run `python3 capture-g1.py --shoulders` followed by `python3 capture-g1.py --shoulders --condition rain`. The Mac replay now records estimated background CPU in each run's `load.json`, the summary and the comparison page. It samples host CPU ticks at launch and exit and subtracts the game's CPU time as a share of all cores. Compare runs under similar load. This estimate covers startup as well as the drive and cannot measure competing GPU work.

### G5 transport

From this directory, rebuild the game and run the transport checks.

```sh
./test-native.sh --traffic
./build-mac.sh --package
python3 capture-g5.py --profile High
python3 capture-g5.py --profile M4
```

Open the printed `index.html` under `Saved/G5`. Each run uses temporary save directories and writes 21 fleet views and 12 playable views at 1440 × 900. The first group shows every road family, all six bus colours, rear lamps and a scheduled river launch. The second keeps the HUD visible while driving and parking, hiring a rickshaw and boarding and leaving a public bus. The script checks the display settings, animation setup, seated hip and ankle positions, vehicle speed, hired distance, fares and bus state in the game logs. Empty startup logs are kept for diagnosis.

Use `./test-native.sh --g1` to replay the purchase, parking and reload with both cameras. Use the [shoulder replay](#shoulder-camera-playtest) for the timed route. See the [vehicle views](../docs/art-direction.md#g5-in-the-game) and [Road 5 results](../docs/banasree.md#g5-transport).

### G4 architecture

After running `./build-mac.sh --package`, capture the same 59 views on each profile from this directory.

```sh
python3 capture-g4.py --profile High
python3 capture-g4.py --profile M4
```

Open each printed `index.html` under `Saved/G4`. The Mac game renders at 1440 × 900 in an isolated user directory. Each gallery includes 28 district views, all 16 ground floors, five Local guide views with the HUD and ten lighting checks. The district log and `District.csv` record the eye position and direction, time, rain and vehicle count. The script checks the graphics settings, image dimensions, animation setup and camera records. A launch that fails before writing a log gets up to two retries. Keep those empty startup logs when reporting failures.

Compare the Bangla and English signs with the [Blender reference](../docs/art-direction.md#g4-architecture-preview). In the guide sequence, compare the phone stripes with the street canopy. Check that the lanterns go out when the kitchen closes. The native suite checks the cloth and trim on all eight profiles and approaches all 300 guide doors from both sides. Use the [Road 5 shoulder replay](#shoulder-camera-playtest) separately for timings.

### G3 characters

The player, household, vendors, residents and pedestrians use original [character meshes](Source/DhakaLife/Cast.h). The 28 looks for each player and the two vendor slots keep their existing IDs. [Cast.ush](Cast.ush) paints the eyes, brows and expressions on the face. UV0 selects a material and pattern for each surface. The two fabric dyes and hair colour stay separate from skin, glasses and jewellery.

Run `./build-mac.sh` before opening the project in the editor for the first time. The build runs the DhakaRig commandlet with `-Cast` to generate `SK_Cast_00` through `SK_Cast_57` in `Content/Dhaka/People`. Those files are disposable build outputs. Edit [Cast.h](Source/DhakaLife/Cast.h) for the shapes or [Proportions.h](Source/DhakaLife/Proportions.h) for joint offsets and rebuild. The commandlet needs the existing skeleton and `M_Cast`. It creates the meshes without reading a character model or face texture. The project retains the original wardrobe for comparisons.

Each generated character has two levels of detail. The distant version samples the same curves less often and keeps the clothing seams, finger bindings, material and skeleton. [DhakaRig](Source/DhakaRig/DhakaRig.cpp) sets separate screen-size thresholds for moving away and coming closer. [People.cpp](Source/DhakaLife/People.cpp) updates the selected level before evaluating each pose because the game ticks the animation itself. Run `./test-native.sh` to check both levels for all 58 designs.

To see the whole cast in 15 stills, run this from the Unreal directory. The first image shows the first four designs. The last shows both vendors. The preview exits without opening a household save.

```sh
./Play.command -DhakaLineup -DhakaProfile=High -RenderOffscreen -unattended -nosound
```

Check `Saved/Lineup-00.png` through `Saved/Lineup-56.png`. Replace `-DhakaLineup` with `-DhakaFitting` for three more poses per group. Look for trouser fabric coming through a tunic at full stride, hands sinking into the lap when seated and skin breaking through the elbow in a reach. Use `-DhakaPortraits` to test dyes, or `-DhakaPortraits -DhakaCasting -DhakaExpressions` to compare gaze and smiles. See the [in-game comparisons](../docs/art-direction.md#g3-in-the-game).

After packaging, run `python3 capture-g3.py` from this directory. Open `index.html` in the new folder it prints under `Saved/G3`. The gallery includes all four poses, the expressions and dye pairs, the HUD, six vehicles, boarding and café scenes. Add `--motion` to save 240 frames of walking, sprinting and reading. If FFmpeg with libx264 is available, the gallery also includes an eight-second video. Each launch uses a fresh temporary save directory in the Mac app container.

The hand sockets still position the props. The material bends each finger toward the palm using its own index in UV0, the animated wrist axes and the current grip. A wave moves the fingertips slightly. The tea exchange leaves the palm open. The animation check verifies grip and release on the bag and phone. The native tests check both hands, skin weights, hem overlap, proportions and portrait colours for every wardrobe design.

### Maya and Rafi

The first G3 looks pair Maya’s red and gold drape and jasmine bun with Rafi’s embroidered navy panjabi and swept hair. Add `-DhakaG2Cast` to play with the earlier heads and outfits described below. Use `-DhakaOriginals` for the earlier Studio wardrobe without the Mint heads. Neither flag changes the saved design numbers.

[Leads.h](Source/DhakaRig/Leads.h) fits two [CC0 South Asian head models from Mint](../MODEL_CREDITS.md#maya-and-rafi) to the Studio skeleton. The importer also sweeps tapered locks along each hairstyle. Maya’s longer waves blend from the head to the spine over her shoulder. [PlayerShape.ush](PlayerShape.ush) reshapes the profiles and moves the cheeks, brows and mouth. [PlayerSurface.ush](PlayerSurface.ush) draws the eyes in bind-pose space. Both irises follow the same gaze vector, and the eyelids mask them during blinks.

[lead_models.py](lead_models.py) checks the original GLBs against their recorded hashes and extracts the geometry and base colours. It writes intermediate files to `Intermediate/Leads`. The Mac build runs this step offline. The editor imports the textures as `T_LeadWoman` and `T_LeadMan` in `Content/Dhaka`.

[Maya and Rafi](../docs/g2-casting.html) wear the red sari and navy panjabi in the first outfit slot. For a focused portrait, run `./PlayPackaged.command -DhakaPortraits -DhakaCasting -DhakaProfile=High -ResX=1440 -ResY=900`. Add `-DhakaG1=night` for night lighting. Omit `-DhakaCasting` for the regular apartment shoulder view. Both cameras use the gameplay gaze. The leads glance around while idle and turn toward a speaker during conversation.

Add `-DhakaExpressions` to the portrait command with `-DhakaCasting` to check a smile, side glance, closed eyelids and speech on each lead. This mode writes eight files named `Expression-00-0.png` through `Expression-01-3.png` in place of the wardrobe stills.

To compare Studio and the current cast in one package, run the following from this directory with fresh output folders. Open `Saved/G2/leads/index.html` for the slider and frame times.

```sh
python3 capture-g1.py --shoulders --condition day --originals --output Saved/G2/studio
python3 capture-g1.py --shoulders --condition day --before Saved/G2/studio --output Saved/G2/leads
```

The first build creates the two G2 lead meshes if they are missing. To regenerate the pair after adjusting the neck fit, build the editor module and run the command below from this directory. It replaces `SK_Lead_00` and `SK_Lead_01` and preserves the rest of the wardrobe. Back up any manual edits to the two assets first.

```sh
python3 lead_models.py
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
"$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/DhakaLife.uproject" \
  -run=DhakaRig -Leads -unattended -nop4 -nosound -NullRHI
```

## Build and test

Install Unreal Engine 5.9, Xcode with the Metal toolchain, Python 3 and FFmpeg. Set `UE_ROOT` if the engine is outside `/Users/Shared/Epic Games/UE_5.9`. From this directory run

```sh
./test-native.sh
./build-mac.sh
./build-mac.sh --package
```

The first command builds a standalone test executable with Apple Clang and uses a temporary save. It exercises data loading, all 201 place spawns, weekly schedules, movement, the map, household routines, outings, bus planning, fare collection and save validation. Its timing covers the C++ simulation and draw list only. It excludes Unreal and Metal.

Run `./test-native.sh --systems` for a smaller check of movement, household plans, banking, upgrades, shop loyalty and bus earnings. It builds the simulation with [small test fixtures](Tests/Systems.cpp) and needs neither the city archive nor the presentation code.

For a repeatable CPU comparison, run `./test-native.sh --benchmark` with the same city data and compiler before and after a change. It measures the native tick at a fixed simulation step of 1/60 second. It reports mean, 95th and 99th percentile milliseconds for street, map, apartment, all 201 spawns, a crowded block and fast-forward. The checksums cover draw IDs and positions, label counts, traffic distances and sampled resident activity and positions. They exclude transient road tile IDs and are a regression check, not an image comparison.

The second command stages offline data and builds the Mac editor module. [Materials.py](Materials.py) authors the environment and character materials. [RoadMaterial.py](RoadMaterial.py) builds the street material from [Road.ush](Road.ush) and generates the tileable noise lookup if missing. The last command also builds, cooks and stages the Mac Development game under `Saved/StagedBuilds`. It is a local development build without distribution signing or notarization.

Run `./Play.command -DhakaPhoneSmoke -RenderOffscreen -unattended -nosound` to capture the street HUD, launcher and nine app screens plus the resident directory in `Saved/Phone-00.png` through `Saved/Phone-11.png`. The test also takes a HUD-free photo through Camera.

Run `./Play.command -DhakaCreatorSmoke -RenderOffscreen -unattended -nosound` to capture the three setup screens, apartment and street in `Saved/Creator-*.png`.

Run `./Play.command -DhakaCreatorSmoke -DhakaTransport -RenderOffscreen -unattended -nosound` to drive and park in Banasree, negotiate a rickshaw ride and get off early. The replay then places the player beside a stopped public bus to check boarding, riding and dismounting. Check `Saved/Transport-*.png` and the transport entries in the game log.

Run `./Play.command -DhakaCreatorSmoke -DhakaInfrastructure -RenderOffscreen -unattended -nosound` for a staged Banasree outage, supply road and restaurant visit. Compare `Saved/Infrastructure-*.png` before and after the delivery. The native test follows two lunches, saves during an outage and tries both tournament actions.

Run `./Play.command -DhakaCreatorSmoke -DhakaLocalGuide -RenderOffscreen -unattended -nosound` for the [Phase 10 playtest](../ROADMAP.md#phase-10-playtest). Inspect `Saved/LocalGuide-*.png` for Maps, the Banasree tea recommendation, the Rampura lunch recommendation and the same Old Dhaka doorway during dinner and after closing. The replay stages each visit. The native suite checks both entrances for all 150 districts. Run `./test-native.sh --audio` for the spatial sound checks.

Run `./Play.command -DhakaCreatorSmoke -DhakaCulture -RenderOffscreen -unattended -nosound` to capture the school run, ride quotes, pitha stalls, Book Fair and iftar in `Saved/Culture-*.png`. The native tests compare routes and crowds, check service breaks and reload a parcel during extended hours.

Run `./Play.command -DhakaCreatorSmoke -DhakaSports -RenderOffscreen -unattended -nosound` to replay the three games at the starting district’s club. Inspect `Saved/Sports-*.png` and the scores in the game log. The native test also covers invitations, early exits, carrom physics and saved results.

Run `./Play.command -DhakaCreatorSmoke -DhakaWork -RenderOffscreen -unattended -nosound` for a staged rental, tea service, staff sales, courier handoff and wallet check. Inspect `Saved/Work-*.png` and the totals in the game log. The replay positions the player at both counters.

Run `./Play.command -DhakaCreatorSmoke -DhakaSocial -RenderOffscreen -unattended -nosound` for a staged introduction, number exchange, invitation, wait and shared bill. Check `Saved/Social-*.png` and the bill in the game log.

Run `./Play.command -DhakaCreatorSmoke -DhakaFood -RenderOffscreen -unattended -nosound` to check restaurant service, buying two groceries in one visit, storing them and starting morog polao. The replay places the player at each stop. Inspect `Saved/Food-*.png` and check the game log for missing actions.

Run `./Play.command -DhakaCreatorSmoke -DhakaHomeWalk -RenderOffscreen -unattended -nosound` to replay walking downstairs to the street, returning by lift, riding down and climbing back up to open the kitchen menu. Check `Saved/HomeWalk-*.png` for unobstructed views of the player on both routes. The game log records the prompt at each E press.

Run `./Play.command -DhakaSmoke -RenderOffscreen -unattended -nosound` for a rendering check. This mode uses a separate `DhakaSmoke.sav` for a save and reload check and exits after 1385 frames. The screenshots in Saved include Sadarghat in daylight and at night (120 and 420), a divided avenue in Banani (480), a local overhead view of Ramna (540), the apartment, the city map and an indoor resident. Compare the two lake views (600 and 660) to check ripple motion and shoreline reflections. Frames 720 and 780 show the same busy junction 15 simulated seconds apart. Frames 840 through 1140 cover entering a tea house, walking to the counter, buying tea, checking the bag and leaving. Frames 1200 through 1320 show a market, a textile shop and a bank. Frame 1380 shows the household budget after buying tea. Smoke tests use Full effects by default. Add `-DhakaPerformance` to test Performance without changing the saved preference. Compare the same viewport and resolution settings after shader warmup.

## Editing the city

The [Blender library](../Tools/Blender/README.md) supplies 118 GLBs for transit, architecture, retail, café furniture, vegetation and shopkeepers. Its guide covers re-exporting mesh edits, swapping Bangla signs and rebuilding the two vendor assets.

Edit [Data/City](Data/City) and start a new play session. Play.command, Play In Editor, the native test and both Mac build modes check the source files before loading or staging the city. To refresh just the archive, run `python3 bake.py` here. To update a packaged app, run `./build-mac.sh --package` again.

[bake.py](bake.py) writes the little-endian, gzip-compressed DHK6 archive to `Content/Runtime/Dhaka.dhk`. The archive and its cache under `Intermediate/Dhaka` are generated locally. SHA-256 checks cover the inputs, baker code and output. Unchanged builds skip conversion. A failed bake stops launch or packaging and preserves the last complete archive.

- [models.py](models.py) reads the street kit in [Data/City/Models](Data/City/Models), landmark GLBs selected by place style, and road and river models from [Vehicles.blend](../Tools/Blender/Vehicles.blend) and [Dhaka.blend](../Tools/Blender/Dhaka.blend). The taxi, sedan, van, SUV, delivery van and sport hatchback keep mesh IDs 37–42 and the existing collision dimensions. The moving motorcycle uses 43. Nearby vehicles use separate body and axle GLBs. The baker groups the same parts into a single mesh for distant views. It excludes obsolete traffic records from Studio.gz. Keep the existing filenames and use triangle meshes with local-space positions, normals, vertex colours and one embedded atlas for textured street models. Apply transforms before export. The extra variants in [scenery](../scenery) are reference assets. Edit street building geometry in [Buildings.blend](../Tools/Blender/Buildings.blend).
- [layout.cpp](layout.cpp) uses the street graph and polygons, building dimensions, district styles and density grid to rebuild terrain, map pixels, scenery, spawn points and resident seating. The baker compiles this helper with Clang. The Python scripts use the standard library.
- The baker reuses `routines.bin` when its inputs match `routines.sha256`. Editing census or density data, district coordinates, road topology or venue routing fields triggers [population generation](../Tools/seed_city.py) in the local cache. A hand-edited `routines.bin` takes priority. Run `python3 ../Tools/seed_city.py` to replace the bundled sample and its signature intentionally.
- [Data/Art/PolyHaven](Data/Art/PolyHaven) supplies the seating, potted plants, vases, crockery, crates and fruit in shop interiors. See the [model credits](../MODEL_CREDITS.md#poly-haven-shop-props) for sources and export settings. The character smoke test shows the seated customers in frame 479 and the market display in frame 499. Frames 519–579 show the lobby, travel agency, salon and florist.
- [Data/Art](Data/Art) also contains artwork recovered from the original export. `Details.gz` contributes to the original layout bounds, `Portraits.gz` supplies the two portraits, and `Studio.gz` holds custom meshes, interiors, dressed characters and animation samples. These finished assets are independent of the optional clothing and furniture sources in `art.bin`.

Run `python3 Tests/test_bake.py` to verify source edits, cache hits, failure recovery and native loading in a temporary copy. The native simulation tests and `../Tools/check_data.py` also check reference counts or checksums for the bundled city. Intentional data changes can change those expectations.

### World generation

[world.json](Data/City/world.json) controls all 150 districts. Run `python3 bake.py` from this directory after edits. The [district report](Intermediate/Dhaka/districts.json) lists each district’s profile, available lots, enabled sites and SHA-256 of its generated site records. Each generated lot belongs to the nearest district anchor in map coordinates. These boundaries approximate neighbourhoods.

The shared layout reserves land around landmarks, samples street frontages and vegetation, then checks spawns against the occupied parcels. The original DHK1 styles keep the placement sequence stable. [world.py](world.py) chooses the visible buildings, height variation, trees and street furniture separately. A lot’s position, orientation and category determine its ID. The district name and unsigned 32-bit `seed` determine its random choices. Changing the seed rerolls the appearance and retention choices across the city while preserving the road graph, lots, household locations and routes.

Edit a profile to change every district that uses it. Districts inherit their profile from `places.json`. To override a profile, set the `districts` object in `world.json` like this.

```json
{
  "Banani": {
    "profile": "luxury",
    "buildings": ["luxury_0", "luxury_1", "office_1"],
    "height": [0.95, 1.2],
    "palms": 0.4,
    "keep": {"trees": 0.8, "wires": 0.5}
  }
}
```

- Choose building names from the first 16 entries of `STREET` in [models.py](models.py). Repeating a name increases its weight. Heights multiply the model’s original height and must be between 0.5 and 2.
- `footprint` sets the minimum width and depth factors for generated buildings. Both must be between 0.6 and 1. The baker samples each dimension up to its original size inside the reserved parcel. This varies setbacks and gaps while preserving address coordinates and lot IDs.
- `palms` is the probability of a palm at a tree site. `keep` gives the fraction of eligible lots to retain on average, from 0 to 1. The groups are `buildings`, `trees`, `stalls`, `lamps`, `rickshaws` and `wires`. Missing groups inherit the profile value or default to 1. The rules can thin existing sites without placing new obstacles.
- Changes to one district regenerate its site records and reuse the other districts, meshes and base layout. The baker repacks the single game archive. Changing roads, terrain, anchor positions or density can affect the shared layout and invalidate lot IDs. Keep place and street node order stable for existing saves.

### Modular buildings

[Buildings.blend](../Tools/Blender/Buildings.blend) supplies 40 editable parts. [The Blender guide](../Tools/Blender/README.md#modular-buildings) shows the ten styles and export steps. Each district has a dominant family and a secondary family. The district name sets their proportions, preferred bay spacing and palette, upper setback and roof mix. These are artistic interpretations of the neighbourhoods.

To change those families, set `"architecture": ["Wharf", "Gallery"]` on a profile or district in [world.json](Data/City/world.json). Sadarghat uses this pair. Pick from Gallery, Courtyard, Commercial, Terrace, Fin, Garden, Frame, Works, Wharf and Arcade. The profile defaults and swatches are in [buildings.py](buildings.py). To keep a single style, use the same family twice and set `"facadeMix": {}`. The `buildings` list still controls the ground-floor shop IDs and baseline heights.

Set `"facadeMix": {"construction": 0.04, "weathered": 0.09, "garden": 0.08}` to use the suburban mix. Each rate is a probability from 0 to 1. Their sum must be at most 1. District settings replace the entire profile mix. A lot gets one draw. If the chosen facade doesn't fit, the lot keeps its usual architecture. Check `facades` in the district report for the actual counts.

- Automatic construction stops at three upper floors and skips potential starter homes, tea counters and florists.
- Weathering applies to residential buildings with up to six upper floors. Planted balconies need at least two residential upper floors.
- An explicit [lot choice](#lot-editor) takes priority. Banasree uses only the Road 5 pins so the benchmark keeps its original building plans.

The world seed, district name, lot position and orientation drive the choices independently per building. The [district report](Intermediate/Dhaka/districts.json) records the style settings and separate hashes for lots and architecture. The baker stores four bytes per building after the site array in DHK6. [World.cpp](Source/DhakaLife/World.cpp) fits the chosen floor count, setback and roof to the lot height. It instances shared floor rows with three levels of detail and roof meshes with two. All distances share the same sockets. The original building triangles are excluded from the runtime archive. Landmarks retain their own models.

### Neighbourhood streets

The `old`, `gulshan`, `mirpur` and `dhanmondi` profiles also select street details at load time. Old Dhaka has arcaded galleries, utility wires, hanging signs and laundry. Gulshan has taller facades with metal sun fins and broad canopies. Mirpur has exposed concrete frames, brick infill and unfinished rooftops. Dhanmondi has brick piers, planted terraces and broadleaf trees.

[streetscape.py](streetscape.py) builds the meshes. Run `swift Tools/shopfronts.swift` at the repository root to regenerate the Bangla signs and posters. [Streetscape.cpp](Source/DhakaLife/Streetscape.cpp) checks the outer pavement for space for carts, parked bikes and building supplies after loading the baked lots. These additional props are outside the lot editor. Fruit stalls use the existing shop interaction. Tea carts and umbrella fruit carts are scenery. The road material draws the paving joints, kerb paint and recessed grilles. Some of those grilles now sit under a row of [concrete lids](#g12-pavements-and-utilities).

[Streets.blend](../Tools/Blender/Streets.blend) adds bicycles, shaded fruit carts, benches with planters, noticeboards with bins, building supplies, utility poles and cable spans. The city chooses street furniture by district after placing the original shops. Nearby utility spans preserve the two original anchor points and stretch only the cables. Run `./Play.command -DhakaStreetSmoke -RenderOffscreen -unattended -nosound` to inspect actual placements near the starting district. The preview hides nearby pedestrians for clarity and saves six views under `Saved/Street-*.png`, followed by eight [tree and wind views](#g6-streets-and-weather) under `Saved/Planting-*.png`.

Run `./Play.command -DhakaDistrictSmoke -RenderOffscreen -unattended -nosound` to capture four views without the HUD for each of Old Dhaka, Gulshan, Mirpur, Dhanmondi, Sadarghat, Banasree and Hatirjheel under `Saved/District-*.png`, in that order starting at zero. Frame 36 focuses on a nearby condenser if one faces the camera, or the lane at Hatirjheel. Frames 46 and 76 show the street. Frame 106 shows the roofline or the two banks at Hatirjheel. [World.cpp](Source/DhakaLife/World.cpp) places the [Poly Haven wall fittings](../MODEL_CREDITS.md#poly-haven-building-details) only on nearby buildings at street zoom. Side shutters and service doors are decorative. Shop entrances remain on the front.

### G11 Road 5 building preview

After rebuilding the Mac editor module with `./build-mac.sh`, run `./Play.command -DhakaG11 -DhakaProfile=High -RenderOffscreen -unattended -nosound`. Look in `Saved/G11-*.png` for the [eight Road 5 views](../docs/banasree.md#g11-building-pilot) and [four more views](../docs/banasree.md#g11-citywide-buildings) in Old Dhaka, Gulshan, Hatirjheel and Keraniganj. Add `-DhakaG1=rain` for the same angles in the monsoon. Each run replaces all twelve images. These views are separate from the [timed replay](#road-5-graphics-baseline).

[buildings.py](buildings.py) cycles through three upper-floor layouts on construction and weathered lots. [rooftops.py](rooftops.py) fits the open deck to the frame and mounts equipment on the finished roofs. The baker and [BuildingPlan](Source/DhakaLife/LifeTypes.h) share mesh IDs 580–597 for the extra rows and roof details. The garden facade adds a satellite dish and tank to the existing Garden rows.

### G12 pavements and utilities

Run the [street preview](../docs/banasree.md#g12-pavements-and-utilities) from this directory after rebuilding with `./build-mac.sh`. Each run writes seven Road 5 views and four district views to `Saved/G12-*.png`. Copy the daylight set before running the rain command. The tree canopy obscures the lower floors in the scaffold overview. Use `G12-Supplies.png` for the pavement beneath it.

```sh
./Play.command -DhakaG12 -DhakaProfile=High -RenderOffscreen -unattended -nosound
./Play.command -DhakaG12 -DhakaProfile=High -DhakaG1=rain -RenderOffscreen -unattended -nosound
```

The [baker](streetscape.py) adds a tied service bundle to the existing cable span. Only the wires stretch between pole sockets. The transformer rack mounts beyond one end. Its tank stops the shoulder camera while [walkers](Source/DhakaLife/Pavement.h) can pass underneath.

[Street placement](Source/DhakaLife/Streetscape.cpp) runs after the shop counters have their final positions. It checks both sides of tile boundaries, keeps the walking strip clear beside new carts and deliveries, and fits ramps to the rise from asphalt to kerb. [Ground queries](Source/DhakaLife/Navigation.cpp) use the same incline as the mesh. The uneven drain lids are shallow enough to step across and keep the pavement's walking height.

Run `./test-native.sh` to check coverage, ramp heights, passing space, apartments and shop access. Run `./test-native.sh --g1` to check the Road 5 placements, the gate approach and both shoulders at the tea handoff in daylight and rain. The [packaged replay](#shoulder-camera-playtest) measures the route separately.

### G13 shops and Bangla lettering

Run the [shop preview](../docs/banasree.md#g13-shops-and-bangla-lettering) after rebuilding with `./build-mac.sh`. The ten views include the Local guide tea counter on Road 5, two Old Dhaka shop pairs, a tin-roofed tong near Hatirjheel and a pharmacy and coaching centre in Gulshan. Copy `Saved/G13-*.png` between runs to keep both sets.

```sh
./Play.command -DhakaG13 -DhakaProfile=High -RenderOffscreen -unattended -nosound
./Play.command -DhakaG13 -DhakaProfile=High -DhakaG1=rain -RenderOffscreen -unattended -nosound
```

[World.cpp](Source/DhakaLife/World.cpp) fits one of 32 shop windows beside an office entrance or on selected apartment buildings. The position of the lot determines the trade and which side of the lobby it occupies. These displays are scenery. The seven retail ground floors keep their original bilingual signs, stock and interactions. Their counter panels sit below the ledge. The guide stripe continues over the front edge of each scallop so you can count the stripes from the pavement.

Edit the names, taglines and paint in [Trades.json](Data/Art/Trades.json) and their displays in [shopfronts.py](shopfronts.py). Keep row order stable to preserve the shop at each address. The baker uses IDs 420–451 for the windows and 452–458 for the counter pairs. From the repository root, run `swift Tools/shopfronts.swift` to render the lettering on macOS, then `python3 Unreal/bake.py`. Run `python3 -m unittest Unreal.Tests.test_shopfronts` to check the prints and mesh bounds and `./Unreal/test-native.sh` for placement, access and canopy colours.

### G14 mixed traffic and parking

Run the [seven daylight views](../docs/banasree.md#g14-mixed-traffic-and-parking) from this directory. The editor writes `Saved/G14-*.png`. The native test checks each fitted bay, school pickup timing, bus doors, filtering, zebra crossings and opposing queues at adjacent junctions.

```sh
./test-native.sh --traffic
./build-mac.sh
./Play.command -DhakaG14 -DhakaProfile=High -RenderOffscreen -unattended -nosound
```

[Streetscape.cpp](Source/DhakaLife/Streetscape.cpp) fits two vehicles at a time on wide undivided roads. Each pair leaves a clear walking strip and reserves part of the near lane. Walk up to either rickshaw to hire it. The parked cars use the existing fleet models with seated drivers. Only your own sedan responds to the driving controls.

The [Uttara sequence](Source/DhakaLife/TrafficPreview.h) starts the same three drivers on one corridor and advances the traffic simulation by 3, 5 and 11 seconds. Look for the left bus door opening, a motorcycle beside the sedan and the queue moving again. The Gulshan shot uses a pupil's scheduled dismissal. School vans are background traffic and leave the resident's own trip and fare unchanged.

After `./build-mac.sh --package`, run `python3 capture-g14.py` for High and `python3 capture-g14.py --profile M4` for M4. Each run writes a gallery under `Saved/G14` and checks that the previews leave no save. Compare the motorcycle at five seconds in daylight and monsoon rain. The school view advances to dismissal, when the weather may have cleared.

Run `python3 capture-g1.py --shoulders --output Saved/G14/citywide` in a fresh output directory to reproduce the [Road 5 comparison](../docs/banasree.md#g14-packaged-performance). Add `--profile High --condition rain --cpu-workers 3` and choose a different output directory for the loaded run.

### G15 neighbourhood identity

Open the [eight-view playtest](../docs/g15.html) locally before looking at the [labelled streets](../docs/banasree.md#g15-neighbourhood-identity). Choose a neighbourhood for each picture. Each location appears twice, once dry and once in rain. The order changes on every attempt. The result screen shows where the player placed each street and the correct answers. Scores stay in the browser tab.

To refresh the views, run these commands from this directory.

```sh
./build-mac.sh --package
python3 capture-g15.py
python3 capture-g15.py --profile M4
```

Each run under `Saved/G15` contains `playtest.html`, a labelled `index.html` and two sets of eight full-size PNGs. The [capture script](capture-g15.py) checks the camera, time, rain, traffic and absence of saves. The CSV files give the simulation minute, rain intensity, active vehicle count and lens position and direction. To inspect the same cameras in the editor, use `./Play.command -DhakaG15 -DhakaProfile=High -RenderOffscreen -unattended -nosound`. Add `-DhakaG1=rain` for monsoon weather.

[Buildings](buildings.py) share a choice of upper floors across roughly 90-metre blocks. About one lot in three draws independently. The two families come from [world.json](Data/City/world.json) or the district's default profile. Pinned facades still take precedence.

[Streetscape.cpp](Source/DhakaLife/Streetscape.cpp) gives each district six trades, one of which appears more often. The district name also determines foliage and the spacing between displays. Half the office and apartment windows keep the citywide selection. The others use local trades, as do the freestanding kiosks. Keep trade identifiers in [Trades.json](Data/Art/Trades.json) in sync with the names in `neighbourhood()`. Kiosks are scenery. Existing shop doors still handle purchases and the Local guide.

The [street kit](streetscape.py) adds planted brick walls, cloth racks, clipped hedges and wave railings in slots 556–559. The fitter adds them after parking, preserving all earlier site indices. It tests the pavement, door and counter approaches, vehicle bays and walking strip. On divided roads only the full-width outer edge qualifies. Lake rails require open water beyond the pavement. Run `./test-native.sh` for citywide coverage, `./test-native.sh --g1` for walking and driving in the four areas and `./test-native.sh --g10` for the full-day trips.

### G16 infrastructure and skyline

Look up along Begum Rokeya Sharani or Kazi Nazrul Islam Avenue between 06:00 and 22:00. Four-car trains run in both directions, pause at each end and reverse. The timetable is fictional. The metro, flyovers and footbridges are scenery. Keep using the existing streets and transit controls. Gates at the level crossings stay raised.

Run the [clearance test](Tests/Skyline.cpp) and reproduce the [skyline views](../docs/banasree.md#g16-infrastructure-and-skyline) from this directory.

```sh
./test-native.sh --g16
./build-mac.sh --package
python3 capture-g16.py
python3 capture-g16.py --profile M4
```

Each gallery in `Saved/G16` has eleven views in daylight and the same eleven in monsoon rain. The last four use a free camera just above sedan eye height. The CSV files record time, rain, traffic and lens pose. For an editor preview, run `./Play.command -DhakaG16 -DhakaProfile=High -RenderOffscreen -unattended -nosound`.

[Skyline.cpp](Source/DhakaLife/Skyline.cpp) follows selected chains of named street links. Recheck the link ranges if the road graph changes. The fitter places piers, stairs, gates and arch bases after the G15 objects and shares their footprints with walkers and the camera. The crossbeams and decks have separate bounds so drivers can pass underneath. [skyline.py](skyline.py) generates slots 460–471 and marks eligible roofs within 25 map metres of a mosque in `venues.json`. Bit 6 of the crown byte selects a minaret. Bits 4–5 still set the upper floor setback.

### G17 everyday street life

On a weekday, look for small groups in matching uniforms near schools from 07:15 to 08:30. They return around dismissal, which varies with the pupils’ schedules. In Gulshan and the office districts, commuters wear ID cards from 08:30 to 09:45 and again from 16:30 to 18:00. Approach a gatekeeper from the front to see a wave.

At a busy tea counter in the morning or after the afternoon tea rush starts, look beside the handoff for friends chatting over glasses of tea. On a dry afternoon, watch for a tennis ball coming off a wooden bat along a narrow lane. The games finish ten minutes before sunset. Pairs take slower walks around sunset, especially near Hatirjheel. Heavy rain clears the games and evening walks. School and office groups carry umbrellas.

These are ambient groups. The existing controls for conversations, shops, apartments and the sports club stay the same. [StreetLife.cpp](Source/DhakaLife/StreetLife.cpp) fits the groups once at load and looks up nearby groups by block. The groups share the street crowd limit and leave room for the player and travellers. [streetlife.py](streetlife.py) builds slots 472–478. The renderer attaches wearables to the head or spine and takes hand positions from the evaluated pose.

Run the [schedule and animation checks](Tests/StreetLife.cpp) and reproduce the [street views](../docs/banasree.md#g17-everyday-street-life) from this directory.

```sh
./test-native.sh --g17
./build-mac.sh --package
python3 capture-g17.py
python3 capture-g17.py --profile M4
```

Each gallery under `Saved/G17` pairs twelve dry views with the same cameras in heavy rain at matching times of day. The dates vary to sample real game weather. The CSV records include time, rain, traffic and camera pose. For an editor preview use `./Play.command -DhakaG17 -DhakaProfile=High -RenderOffscreen -unattended -nosound`. Add `-DhakaG1=rain` to see the wet streets.

### G18 atmosphere and sound

Listen by the planted walls in Banasree early in the morning. Turn toward the bird calls and the sound of sweeping. At night, listen for crickets. In Old Dhaka the crates, weighing pans and market murmur follow opening hours and service breaks. At Hatirjheel the water grows louder as the street recedes. Listen for frogs on warm evenings and water running through grates in heavy rain.

[Atmosphere.h](Source/DhakaLife/Atmosphere.h) uses the simulation calendar and weather. Krishnachura clusters turn from green to coral and saffron in spring. Cannas bloom through the monsoon and into autumn. Look for a tabby on a bench, a dog asleep underneath or a myna on a lake rail. The [meshes](atmosphere.py) use the furniture transforms and add no collision or interactions. Birds and cats leave exposed perches in heavy rain.

The [road material](Road.ush) sends highlights down the gutter toward the existing low spots. [Exterior](Exterior.ush) dims shop signs with the pavement lights after closing. Rebuild both materials and the staged Mac game before capturing.

```sh
./test-native.sh --g18
./test-native.sh --audio
./build-mac.sh --package
python3 capture-g18.py --profile M4
python3 capture-g18.py --profile High
```

The first command checks placements and writes `Saved/DhakaAtmosphere.wav`. Each segment lasts six seconds. The order is Banasree morning and night, Old Dhaka evening, after closing and Friday break, Hatirjheel morning and evening, then a Banasree drain in heavy rain. This isolates the spatial mixer. Use the [Mac listening commands](#checking-the-complete-mix-on-mac) to include the other channels.

The [gallery](../docs/banasree.md#g18-atmosphere-and-sound) pairs twelve dry views with the same cameras and local times in monsoon rain. The first pair samples winter dawn. The remaining dry views are in May. Open `index.html` in each new folder under `Saved/G18` for the full images and camera records.

### Lot editor

Run `python3 bake.py --inspect "Banani 11"` and open [editor.html](Intermediate/Dhaka/editor.html) locally. Select the stall in **Find placed object** to see the bundled placement. You can substitute any district name from `places.json`. Drag to pan, scroll to zoom and select a lot. You can hide or restore it, choose another model in the same category or set a building height multiplier. The map shows footprints and override outlines. The game renders the selected models and heights after baking.

Choose **Download world.json** and review the changes before replacing `Data/City/world.json`. The download contains the whole configuration as of export. Re-export before each editing session to include intervening changes. Each inspection replaces the generated editor and [base lot inventory](Intermediate/Dhaka/lots.csv) and leaves the game archive untouched.

For direct edits, add a `lots` object to a district. Use the exact hexadecimal lot ID as the key and an object such as `{"model": "office_0", "height": 1.1}` or `{"enabled": false}` as the value. For buildings, `widthScale` from 0.6 to 1 narrows the generated frontage around its centre without changing depth or height. The Gandaria corner uses 0.62 to clear the path to the neighbouring Dhaka Hotel. A pinned lot is enabled by default, even if a retention rule would hide it. Remove the key to restore procedural choices. If a layout change invalidates an ID, remove it or use the new inventory to select a replacement. Invalid edits stop the bake and leave the last working archive in place.

Use **Upper floors** on a building lot to set `facade` to `weathered`, `construction` or `garden`. Choose `standard` to bypass the district mix or **Generated** to restore it. These options preserve the ground-floor model and address. Manually choosing construction removes the building from the starting homes. Raising a finished building to two or more upper floors can change the three closest eligible homes. Run `./test-native.sh --g1` after editing Banasree to check the default gate and walk back from Road 4/A.

### Free-form placements

In the [lot editor](#lot-editor), pick one of the 22 street models and press **Place**. Move the pointer to preview the footprint and click anywhere on the map to place it. **Esc** cancels placement. Drag a placed object to move it, or select it from **Find placed object** and enter exact coordinates. You can change its model, rotate it, resize it, duplicate it or delete it. The short line indicates the yaw direction. Switching models restores the new model’s default dimensions.

Blue outlines mark manual objects. Red dots mark player spawns. The editor and baker reject buildings, stalls or parked rickshaws covering a spawn. The editor warns when the center falls on a displayed road or enabled lot, or is closer to a different district. Check the whole footprint yourself. Objects can overlap scenery or water, and traffic keeps its original routes. The map shows the selected district’s objects only. A placement belongs to the district in which you created it, even across a boundary.

Use **Download world.json** as described above or add a `placements` array inside a district in `world.json`. For example, a district entry can contain the following objects.

```json
{
  "placements": [
    {"model": "stall", "x": 784.5, "z": 1045, "yaw": 90},
    {"model": "tree", "x": 797, "z": 1045, "width": 12, "depth": 12, "height": 24}
  ]
}
```

Only `model`, `x` and `z` are required. Coordinates and dimensions use map metres. Positive X goes right and positive Z goes down. Yaw defaults to 0 and turns clockwise from up. Width and depth range from 0.1 to 100 metres and height from 0.1 to 250. Parked rickshaws have fixed dimensions. Overhead wires allow depth changes only. The seed, automatic thinning and generated lot IDs have no effect on placed objects. Run `python3 bake.py` to apply changes. Repackage to update a standalone app.

## Citywide rendering

At street zoom, [Stage.cpp](Source/DhakaLife/Stage.cpp) draws nearby foot, tyre and street furniture contact shadows into a single 512 × 512 map. The road material samples it on paving and asphalt, including reflections in puddles. The map follows the player in whole texel steps. Shoe shadows use the final animated ankle positions and soften as each foot lifts.

[Pavement.h](Source/DhakaLife/Pavement.h) supplies the same obstacle footprints to the player, the shoulder camera and background walkers. Trees and lamps use the bottom of their mesh, and overhead spans block only at the two posts. Passersby look for a lateral gap around people and objects, then return to their walking line. If neither side has room, the game can still omit that background character for the frame. Run `./test-native.sh --population` to check crowd spacing and paving at all 201 spawns.

Run `./build-mac.sh` after editing a shader. [Exterior.py](Exterior.py) builds `M_Exterior` from [Exterior.ush](Exterior.ush) after the road material has generated its shared noise texture. Street model IDs select building, foliage, stall and lamp finishes. The terrain uses the baked land-cover colours to distinguish soil, park and river. The city map, interiors, characters and roads keep their own shading paths.

[facades.py](facades.py) supplies shop joinery to the Blender generator. Vertex alpha codes 71–74 select steel, cement, ventilation grilles and brass. Codes 76 and 78 mark brick and glazing. The exterior shader uses broad plaster tones, soft brick edges and restrained glass highlights.

[DhakaMode.cpp](Source/DhakaLife/DhakaMode.cpp) sets the sun size, shadow strength, sky fill and local lights. [WeatherRender.cpp](Source/DhakaLife/WeatherRender.cpp) adjusts the light and haze with the clock and weather. For the G2 look, keep plaster, pavement and textiles matte. Use broader highlights on painted vehicles and stronger reflections on glass and standing water. Check [both replay routes](../docs/art-direction.md#checking-a-change) after changing shared light levels.

The mills use a separate Poly Haven roller door at close range. Tea sets and florist displays share the interior props and appear when the camera is in front of the shop and within five world units of the counter line. The farthest detail level omits the added fittings, including connected strips of awning trim. Run `./Play.command -DhakaFacadeSmoke -RenderOffscreen -unattended -nosound` to inspect all 16 building fronts with their district details in `Saved/Facade-01.png` through `Saved/Facade-16.png`.

[Exterior.ush](Exterior.ush) uses each glazed bay’s number and its floor’s world position to light rooms at dusk. The baker maps the recessed glass at local Z −0.024 to U between −4 and −3. The integer part of V identifies the room, while the fraction gives the height within the pane. This keeps blinds and curtains aligned as the renderer changes detail levels. Glass balcony rails have U −1.5 and stay unlit. When changing the shop atlas, retain the sign bands used by the ground plates and the shop lights. The same noise texture supplies surface detail on masonry, roads, vehicles and clothing. Clothing uses the character's unanimated coordinates so the weave moves with each limb.

At night, nearby motor vehicles project a low beam from the centre of their headlamps. Full effects allows six beams and Performance allows two. Vehicles beyond that limit retain their illuminated lenses. [Stage.cpp](Source/DhakaLife/Stage.cpp) assigns finish 1 to the white forward lamps on both detail levels, leaving brake lights, indicators and indoor lights on finish 0.

Run `./Play.command -DhakaLightingSmoke -RenderOffscreen -unattended -nosound` to compare the same street in daylight and at night. In `Saved`, frames `Lighting-059.png` and `Lighting-089.png` face an oncoming taxi. Frames 119 and 149 show the storefronts from above at night and in daylight. Compare frame 89 with 179 for dry and wet asphalt. In 209 the taxi moves closer, and 239 looks towards the shops. Frames 269, 299 and 329 hold the same intersection in morning light, twenty minutes before sunset and in nighttime rain. Frames 179 onward set wetness and puddle depth for the preview only.

At city map scale (zoom above 28), the HUD covers the entire viewport, so the game skips Unreal's 3D view while keeping the simulation and controls active. Street views keep up to 150 recent road tiles, plus any extra tiles visible in the current frame. Only inactive tiles can be evicted.

In perspective views with Full effects, [Stage.cpp](Source/DhakaLife/Stage.cpp) uses one mirrored view for nearby water, street puddles in daylight and wet streets at night. The capture is 512 pixels wide and excludes the terrain, road tiles and precipitation to avoid reflecting the surfaces back into themselves. It skips secondary reflections and dynamic shadows. Waves distort the river image. [Road.ush](Road.ush) varies reflection strength and blur with viewing angle, roughness, wetness and puddle depth. Overhead views skip the capture.

Shop lights pick up colour from the illuminated band of each facade texture when it loads. A soft fill on lighting channel 1 helps outdoor pedestrians stand out between pools of light. Both profiles keep up to twelve street and shop lights. The nearest two in Performance and four in Full effects can cast dynamic shadows. As two fixtures trade places, the shadow fades while the light stays on.

[models.py](models.py) creates up to two smaller meshes for each street model. It removes small disconnected parts as units, preserves the original vertex attributes and skips levels that save less than 5% of triangles. The extra IDs are 701–720 and 801–820. Rain trees, feather palms, mango, mast trees, krishnachura, fan palms and coconut palms each have three detail levels. The five additional forms occupy IDs 882–896. A stable hash of the planting position controls species, orientation, crown width and height at every detail level. [Canopy.tga](Data/Art/Canopy.tga) cuts out the leaf sprays and individual palm leaflets in the colour and shadow passes. [World.cpp](Source/DhakaLife/World.cpp) selects a level by the projected footprint, with separate thresholds for approaching and receding. All levels use the full model's atlas, pivot and transform.

`./test-native.sh` compares the submitted street scenery triangle count with full detail across all 201 spawns at 1280 × 720. The smoke test logs mean elapsed time over the 30 frames before each screenshot. This includes engine and presentation overhead and can vary with shader compilation and frame caps.

## Weather and seasons

New games begin on May 1. The game clock drives the pre-monsoon, monsoon, post-monsoon and winter seasons. Sunrise and sunset shift through the year. The phone shows the season, current conditions and relative humidity. The street HUD flags rain and fog. Cloud cover and wind change as rain fronts move through. Humid air softens distant views, while low winter fog is thickest around dawn and clears through the morning. [Bangladesh Meteorological Department climate normals](https://bmd.gov.bd/file/2016/08/17/pdf/21827.pdf#page=6)

Rain collects along gutters and spills onto low pavements. Each street has a simulated drainage rate based on its width and a stable street seed. Deep water slows walking and traffic. When the rain stops, road crowns and well-drained streets clear first. Watch for tyre spray near the kerb while water remains.

Umbrellas reduce exposure. Awnings keep off direct rain, and clothes dry faster indoors. Walking through standing water muddies shoes and lowers cleanliness. Getting soaked costs a little joy while outside. A shower at home clears both effects. Each housemate’s clothing and shoes are saved separately.

Rickshaws charge a 10%, 25% or 40% rain premium rounded to the nearest taka. The phone, travel agencies and parked drivers offer fewer destinations and longer pickup times in heavy rain. Drivers decline pickups and drop-offs in 12 cm or more of standing water. Try moving to a drier street or waiting for the street to drain.

Wind moves tree crowns, market awnings and loose fabric. Thunder follows lightning during storms. Pause to hold the weather at the current game time.

Residents with umbrellas open them on wet streets. Walkers skirt flooded patches when there is room on the pavement. In heavier rain they gather under shop awnings before continuing. Residents can move or cancel shopping and visits when a downpour affects their departure or return. Essential commutes allow more travel time. Cars, rickshaws and buses slow in low visibility or on wet roads, with **Weather delay** shown in the bus status. The Resident and Day panels show shelter, umbrella use and changes to plans.

Run `./Play.command -DhakaWeatherSmoke -RenderOffscreen -unattended -nosound` to capture fair weather, monsoon rain, lightning and winter fog in `Saved/Weather-*.png`. Weather and road wetness are reconstructed from the household clock when a save loads.

## Citywide traffic

Cars and vans use curved wheel arches, sloped glass, door seams and Bangla plates. Nearby vehicles render the windshield and window panes in a separate translucent section with M_Glazing. This exposes the driver, dashboard, seats and fittings inside. Distant traffic retains the opaque, single-section material. Finish 247 marks upholstery. Ambient vehicles use [lightweight seated figures](../Tools/Blender/occupants.py). A hired cycle carries animated characters on the saddle and rear bench. Their positions follow the same chassis tilt as the wheels and footboard.

The six bus colours share a stepwell on each side. On entry and exit only the panel beside the passenger slides back. The opposite door stays shut. Both glazed panels move with the body at close range. Distant buses include both doors in the combined mesh.

At close range, each axle samples the surface under its tyres. The chassis follows the grade and sideways tilt. Motor vehicles dip when braking and lift slightly on acceleration. The wheels turn independently of this pitch, while lights and seated passengers follow the body. Distant vehicles use the combined mesh and a single height sample.

Use **B → Follow bus** on an active line to see speed, waiting and boarding status. Traffic keeps left. Motorcycles filter through slow queues, and pedal rickshaws favour gaps near the kerb. Both check the available width, nearby pedestrians and room to merge. Cars can pass slower rickshaws on wide, undivided roads. Drivers vary in acceleration, following distance and patience. At unsignalled junctions, waiting time, road width, proximity and driver assertiveness decide who goes first. A queue filling the exit can hold vehicles at the previous junction even on green.

Ambient buses stop at irregular distances outside junctions to exchange passengers. Household buses call at intermediate stops when somebody wants to get off or a passenger is waiting in their direction. Players can board household lines and the solo public service. Ambient buses are scenery. At street zoom, look through the windows for drivers and riders. Wheels turn with distance travelled. Brake lights respond to deceleration and stops, and amber indicators flash for turns, lateral moves and bus pickups. A sudden obstruction or a prolonged close blockage can trigger a horn from the affected vehicle. A driver waiting at a red light alone stays quiet.

Run `./test-native.sh --traffic` for controlled gap, pickup, spillback and vehicle rendering checks. Run `./test-native.sh --audio` to check the horn triggers and hear the soundscape. For close views of the motorcycle, bus, taxi and CNG, run `./Play.command -DhakaTrafficSmoke -RenderOffscreen -unattended -nosound`. Add `-DhakaTransitSmoke` for front and rear views of the CNG, bus and cycle rickshaw from the [Blender library](../Tools/Blender/README.md). The six images under `Saved/Traffic-*.png` show the same vehicle parts used on the street.

[Traffic.cpp](Source/DhakaLife/Traffic.cpp) assigns each link the nearest district’s half-hour congestion profile. It infers signal locations and phases from road widths and approach angles. The bundled map does not provide surveyed traffic lights or live traffic. Every controlled approach needs room for a signal on the pavement. Where a post cannot fit, the junction uses yield rules. Opposing major approaches share a 40-second cycle with amber and all-red intervals. Resident crossing checks, vehicle decisions and rendered lights read the same phase.

Up to 160 nearby drivers retain their position and speed, including behind the camera. Distant ambient traffic uses clock-based route positions until it enters the active area. Household buses continue to simulate on the map and indoors, including stops, signals and fares. Local background traffic and its queues are transient.

## Resident journeys

Press **B** to plan a line. Pick two terminals and check the preview for the number of named residents who could reach different stops at both ends of a scheduled trip. The game adds intermediate stops along the road. A home or destination qualifies if a stop is within a kilometre on the street network.

**Transport** shows real queues and occupied seats for your selected line. Choose **See queue** or **See rider**, then **Follow in 3D** to follow an individual. **See day** shows the planned schedule alongside their wait, fare negotiation or time left to arrive. After arrival it shows the journey duration and any delay.

On solo trips of at least a kilometre, residents compare walking, a rickshaw and each affordable direct bus. Short trips and outings with young children stay on foot. A resident walks to the stop, waits for a bus heading the right way and pays from their own wallet when a seat opens. Riders get off before the queue boards. They walk the rest of the way to their destination. If the wait grows too long, they can ask a rickshaw driver for a price or walk from the stop. Retiring a service refunds passengers still on board and lets them continue from a nearby street node.

The clock keeps running in traffic. A late arrival raises stress and leaves less time at work. A delayed return can cancel a later outing. Residents remember the outcome separately for each destination and direction, so a bad morning can change the next morning’s route without changing the ride home. Rickshaws use local congestion and weather along their route. Near the camera they join the same traffic queues as other vehicles.

## Resident behaviour

Press **L** for the population across the whole map and the activity totals for this minute. The city figure uses the 2022 census. The outskirts figure estimates the population of the mapped fringe from WorldPop. Named profiles and their households are included in the total.

The baker divides each thana among its neighbourhoods by residential grid mass. Each district has a range of IDs. The first row contains its named residents. Subsequent rows reuse their schedules with offsets from −30 to +30 minutes. The simulation counts rows that share an offset together. Only named residents have persistent social records and full trips.

For street views, roughly half the remaining IDs are assigned to their home district and a quarter to each of their two destination districts. Longer streets, dense blocks, trip endpoints and nearby sights attract more people. Travel, shopping and visiting each have a different chance of appearing outdoors. These are gameplay estimates. Passersby walk on a local stretch of pavement. The view prioritizes nearby walkers and shares a limit of 112 background characters with shop staff and riders.

Run `./test-native.sh --population` to enumerate every ID, verify the activity totals, compare morning and nighttime crowds and measure pedestrian draw counts at all 201 spawns.

Press **L** and choose **Find a walker**. The follow view and resident panel show what the person is doing now. The day schedule still shows the planned trip. At normal speed you can see walkers pause at a kerb, wait for signals and passing traffic, then cross. Nearby residents from the same family or district can stop for a chat. Walk towards an oncoming resident to get a greeting. During shop hours, people on shopping trips or visits can look at displays or speak to a shopkeeper. These exchanges use gestures and leave the household wallet unchanged.

[Residents.cpp](Source/DhakaLife/Residents.cpp) runs a native C++ priority selector for scheduled walkers near the street camera. A crossing takes priority over conversation, greetings and shopping. Young children stay with the adult whose trip they share. Timers use game time, with short stops limited by the remaining trip time. The resident catches up along the same route. A large time jump, the city map, entering the apartment or loading a save returns the simulation to scheduled positions. The gestures end, while the social and financial effects persist.

### People and shops

At normal speed, watch for friends falling into step after a chat. They glance at each other, take turns speaking and look ahead again. They separate at crossings, when their routes diverge or when they need to catch up. Age and temperament affect walking pace, posture and arm movement.

On dry streets, walkers sometimes check a phone or wipe their brow on a humid day. Look for a grocery bag on the way home from shopping. Inside a shop, watch the clerk arrange cups or packages, then walk up to interrupt them and order at the counter.

Residents may nod if you’ve spoken today, give a warmer greeting after a gift or recall an earlier wave when you introduce yourself. Maya and Rafi have separate histories with each person.

Walk up to a scheduled resident and press **E** to introduce yourself. **View profile** shows their favourite food, personality, occupation, wallet, inventory, mood, reputation and goal. Tap a family member or friend to see their profile. After you meet, you can offer food from the household bag once per day if they have space. The game offers their favourite first. Generous friends and close friends may share a snack in return.

Press **L** and choose **People & shops**. Tap a resident to send a message while they’re awake. Solo players must [exchange numbers](#dinner-with-a-resident) first. You can catch up once per day in person or by message. Meeting in person builds friendship faster. A passing wave leaves a memory and still lets you introduce yourself. Friends can mention you to another member of their household or a friend.

Tap a shop in **People & shops** to pin the exact entrance. Buy something there on three different days with the same housemate. Starting the next day, the shopkeeper remembers your last order and gives you **10% off**. The menu shows the final price. On Fridays through 21:35 you can also join them for tea once that day. Tea takes 15 minutes and raises Social and Fun. Counters, displays and tables share a history. Other branches and signs have their own customers.

[Social.cpp](Source/DhakaLife/Social.cpp) uses the resident ID and household data to generate stable traits and ties. At midnight, residents earn pay for completed shifts or receive household allowances, eat from their bags and make progress on savings, school, visits or errands. Reaching a goal improves their reputation and lifts the mood of people close to them. Nearby chats and purchases can change mood or inventory before midnight. Residents spend their own money. In solo play, orders at a storefront reduce the stock available to the player. These are fictional gameplay values. Shopkeepers have address-based customer memories and no separate walking schedule.

## Character animation

Movement accelerates and brakes in character metres on streets and in shops. The street camera shortens its boom against oriented obstacles and eases back out when clear. At very short distances the player mesh hides to keep the view unobstructed.

[DhakaAnim.cpp](Source/DhakaLife/DhakaAnim.cpp) blends a running stride, arm swing, leaning and pivot steps over the existing clips before terrain correction. Two-bone arm IK reaches for the counter and vehicle handrail and positions the wrists for props. A nonempty shared bag puts a tote in the street player's hand. Opening the phone while standing takes priority over a rain umbrella. Physical rickshaws and buses play boarding and dismount sequences. Solo phone bookings and travel counters use the same street routes as parked drivers.

The G3 cast lowers the head joint by 14 cm and shoulders by 11 cm before arm and foot IK. The knees, ankles, pelvis and arm lengths retain their original dimensions. G3 paints animated eyelids over both irises. Earlier Studio designs use the eye bone for blinking. Both wardrobes use wind and stride to move loose hair and clothing. Street crowds vary in build, facial proportions and woven patterns. Each variation is tied to the person so it survives reuse of a skeletal mesh component.

Voiced outings use a 40 ms window of the neighbour’s recording to drive mouth opening. Unvoiced conversations use timed gestures. [CastPortrait.h](Source/DhakaLife/CastPortrait.h) draws the selected head and collar at 192 × 192 with a simplified smile for the HUD and phone. The two household members have separate cached portraits. Changing the outfit, fabric or hair updates the corresponding portrait. The earlier wardrobe flags retain the original icons.

Add `-DhakaDetailSmoke` to a character or traffic preview to move in close to the driver, seats and faces. It uses the same screenshot filenames.

Run `./Play.command -DhakaCharacterSmoke -RenderOffscreen -unattended -nosound` for stills under `Saved/Character-*.png` covering the tote, phone, wardrobe, shoulder view, six vehicles, ride transitions and an outing. Frames 379–419 show the grocery bag, phone, forehead wipe and walking conversation. Frames 439 and 459 show the clerk arranging goods and serving a customer. The log reports wrist targets, eyelid scale and sprint foot lift under `Dhaka body`, and head turn, eye offset and forehead reach under `Dhaka expression`.

Run `./Play.command -DhakaMotion -RenderOffscreen -unattended -nosound` to capture 240 frames in `Saved/Motion` at a fixed simulation step of 1/30 second. The player walks, jogs, sprints, turns and stops, then a housemate walks to the sofa, sits and reads. This uses the smoke-test save. To view the sequence, run `ffmpeg -framerate 30 -i Saved/Motion/Frame-%03d.png -pix_fmt yuv420p Saved/Motion.mp4`.

Open `Content/Dhaka/People/ABP_Person` in the Animation Blueprint editor. The player, household, pedestrians, residents and riders use the same 17-bone `SKEL_Person` skeleton across 58 G3 designs. The 58 Studio meshes and the two G2 lead designs use it too. Edit the sequence evaluators and the blend times in the AnimGraph. The input order matches `Dhaka::Clip` in [LifeTypes.h](Source/DhakaLife/LifeTypes.h).

| Action index | Sequence | Time input |
| --- | --- | --- |
| 0 | Idle | ActivityTime |
| 1 | Walk | StrideTime |
| 2–8 | Sleep, Sit, Desk, Reach, Read, Talk, StandTalk | ActivityTime |
| 9 | Pedal | StrideTime |
| 10–13 | Wave, CheckRoad, Browse, Order | ActivityTime from the start of the interaction |

Residents wave when greeted, scan both directions at a crossing, lean towards shop displays and reach towards shopkeepers. The smoke test samples the four clips through the Blueprint and logs hand positions and head movement under `Dhaka gestures`.

[Animation.cpp](Source/DhakaLife/Animation.cpp) tracks phase, facing and position per character. ActivityTime runs over a six-second loop. In a conversation the pair share a turn clock, so the listener can glance back, smile and nod before speaking. The [tea handoff](Source/DhakaLife/Serving.h) reserves time for both palms to meet before the cup changes hands. StrideTime runs over a one-second loop driven by distance travelled. During fast travel, the playback limit follows the walker’s pace and stays at 2.4 cycles per second for the player. [People.cpp](Source/DhakaLife/People.cpp) supplies these inputs to each visible character’s Blueprint and reuses skeletal mesh components as people leave view. The book follows the evaluated hand bones.

**Dhaka Terrain Foot IK** runs after blending. [People.cpp](Source/DhakaLife/People.cpp) traces each ankle against surfaces that block Visibility. It uses the street triangles under each foot as a fallback outdoors and the local floor for interiors. The solo [apartment stairs](Source/DhakaLife/Stairs.h) use the same 18 tread positions for rendering and ankle targets. The camera and player still travel on the original ramp. Other steps and ramps need collision that blocks Visibility. Traces reach 26 cm above and below the base at full character scale. [DhakaAnim.cpp](Source/DhakaLife/DhakaAnim.cpp) adjusts the pelvis, solves both legs and tilts planted feet to the surface normals. Sleeping and pedalling bypass the solver. Select the node to tune Strength and Ankle Height. Both smoke and motion modes log `Dhaka ABP test` with the ankle heights on a tilted step, surface alignment and stride displacement.

The [DhakaRig commandlet](Source/DhakaRig/DhakaRig.cpp) builds the meshes, sequences and Blueprint from the Studio and Blender data in the city archive. The two vendor meshes use designs 56 and 57 outside the household wardrobe. [Studio.h](Source/DhakaRig/Studio.h) contains the offline pose sampler. To regenerate the assets, close the editor, move the entire `Content/Dhaka/People` directory outside `Content` as a backup and run `./build-mac.sh`. A normal build preserves edited assets and reports missing files in a partial set. Regeneration creates a fresh graph, so keep any custom edits you want to reapply.

[Portrait.h](Source/DhakaRig/Portrait.h) reshapes the bind pose and transports normals. It samples the scalp and beard by surface area and adds tapered locks weighted to the head. The hair shader reads the region from vertex alpha and strand coordinates from negative UVs. To replace just the 58 skeletal meshes after changing the sculpt, back up manual mesh edits, run `./build-mac.sh` and invoke the editor with `DhakaLife.uproject -run=DhakaRig -Wardrobe -unattended -NullRHI`. This preserves the skeleton, clips and Blueprint.

The four original outfits lack dye masks in the Studio source. The importer derives both masks from garment colours and bone assignments, shapes the shoulders and collar, and samples finer locks for the scalp and beard. To regenerate only `SK_Person_00` through `SK_Person_03`, follow the mesh backup and build steps above and use `-Originals` in place of `-Wardrobe`.

For the earlier cast, [Materials.py](Materials.py) builds a separate `M_Player` for the selected character and wardrobe preview. [PlayerShape.ush](PlayerShape.ush) shapes the face in the animated head frame. [PlayerSurface.ush](PlayerSurface.ush) adds skin shading, iris detail, hair fibres and fabric texture. The crowd keeps `M_Person`. A Mac build regenerates the material when either shader file changes.

## Implementation

### M1 shared city

Run `./test-native.sh --m1` from this directory. The [shared city test](Tests/SharedCity.cpp) starts a city with no local view, adds two players in turn, moves one from Banasree to Gulshan and removes both. It checks that the clock advances once, both streets stay active, the same driver appears only once and a player's map, clothing, contacts and money stay private. It also runs a player without a view and checks the empty city at midnight. This runs in one process. The Mac game still launches offline.

| Owner | Responsibility |
| --- | --- |
| [CitySimulation](Source/DhakaLife/Simulation.cpp) | Load the city once with `start(data)`. Call `advance(minutes)` once per simulation step. The clock, weather, named residents, buses, traffic, shop stock and deliveries belong to the city. |
| [PlayerState](Source/DhakaLife/Simulation.h) | Register a player for the lifetime of the object. Each player has a session ID, avatar, household, sedan, contacts and purchase history. Direct an action to that player with its target, such as a bag slot for `wear` or a resident ID for `greetResident`. |
| [Game](Source/DhakaLife/Life.h) | Construct `Game view(world)` for a local player in a running city. Each view handles its own input, camera, menus, audio cues and draw lists. Its frames cannot change the shared clock speed, skip time or write a local save. |

Keep the city at a stable address and destroy its players and views first. Use a single simulation thread. The city tracks active players in ID order. When a player opens the map, nearby traffic continues around their street position. In offline mode, `Game` owns the simulation and retains the existing camera previews, time controls and DhakaNative10 autosave. Run `./test-native.sh` for solo and household reloads and `./test-native.sh --g10` for the dry and rainy day trips.

### M2 dedicated server

The [Mac launcher](server.py) runs Unreal in dedicated server mode on loopback. The game port is UDP 7777. The server has no local player, viewport, rendering, audio or offline save. The default guest test starts a fresh city at 08:00 on each launch. Use [M3](#m3-accounts-and-durable-saves) for persistent characters and a clock that resumes.

From the `Unreal` directory, use the same Xcode and UE 5.9 installation as the Mac game. Set `UE_ROOT` if the engine is outside `/Users/Shared/Epic Games/UE_5.9`. Build once and repeat after changing C++ or city data.

```sh
python3 server.py build
python3 server.py start --world dhaka
python3 server.py status
python3 server.py restart
python3 server.py stop
```

The build bakes `Content/Runtime/Dhaka.dhk` and compiles the editor module. Start launches a background `UnrealEditor -server -nullrhi -nosound` process and waits for completed ticks. Add the same `--port` to each command to use a different port. Stop sends a local request addressed to the current instance and waits for the port to be released. Restart keeps the world name and changes the instance ID.

Check `Saved/Server/7777.log` for startup errors. The server publishes `Saved/Server/7777.json` every second and on joins, departures and shutdown. Status reports the world name, instance, game module build fingerprint, engine build, process ID, port, connection counts and last completed tick. The clock is `minute + fraction` since day zero. For example, minute 1440 is the first midnight. If an active report is over five seconds old, the status command marks it stale.

The [server game mode](Source/DhakaLife/DhakaServer.cpp) loads one `CitySimulation`. A login adds one session player and logout releases it. The [clock](Source/DhakaLife/ServerClock.h) advances 16 times a second, with 128 ticks per game minute. Each frame can process eight steps and carries any remaining time forward.

```sh
./test-native.sh --m2
python3 server.py test
```

The [native test](Tests/Server.cpp) links without presentation code. It checks delayed frames, stock replenishment and resident schedules across midnight. The Unreal test uses a separate port (17777), starts at 23:59 and waits for the empty city to cross midnight. A second Unreal process connects, receives the server instance and tick by RPC, then exits. The test checks continued ticks, one rollover and the same instance through logout, restarts at 08:00 and stops both processes.

**Standalone server build.** The installed Mac distribution rejects `TargetType.Server`. With a server-capable source build, set `UE_ROOT` to that checkout and run `python3 server.py build-target` to compile [DhakaLifeServer](Source/DhakaLifeServer.Target.cs). This command compiles the target only. Cooking and staging a standalone server have not been verified on this machine. The commands above use the editor executable in dedicated mode.

### M3 accounts and durable saves

The dedicated Mac server has an opt-in PostgreSQL mode. The M3 probe tests login and purchasing. Use [M4](#m4-walking-together) for a playable street view. An operator creates each account and issues a short-lived ticket for its character. Keep this on localhost. Public login and encrypted game transport are outside this test. Solo and household play continue to use DhakaNative10.

**Run the tests** from `Unreal` with PostgreSQL 18 installed. Each test starts and stops its own temporary cluster on a private Unix socket. No running database is required. The build looks for libpq in Homebrew on Apple silicon and the PostgreSQL 18 installer directory. For other installations set `PG_INCLUDE` to the directory containing `libpq-fe.h` before building, `DHAKA_LIBPQ` to the full dylib path and `PG_BIN` to the directory containing `psql`, `initdb` and `pg_ctl`.

```sh
python3 server.py build
python3 test_schema.py
./test-native.sh --m3
python3 test_m3.py
```

The [native test](Tests/Online.cpp) holds two characters at once and refuses an occupied character, an expired or reused ticket, the wrong world and a second server for the same world. It exits immediately after a sale, advances the database's downtime across midnight and loads a separately baked archive sorted by place name. Banasree moved from position 101 to 25 and Adabar from 0 to 3. Both characters returned to the right spawn. Forcing receipt insertion to fail left the wallet and bag unchanged.

The [Unreal test](test_m3.py) uses UDP 17778. Nadia bought one milk tea and Karim bought nothing. After a server restart Karim joined first with Tk 2,500 and an empty bag. Nadia returned with Tk 2,480 and one milk tea. Her retry returned the same receipt ID, original tick and balance. The database held one sale.

**Keep a local world.** Use a dedicated empty database with a role that can create a schema. Set the usual libpq connection environment for that database and run [initialization](Online/schema.sql) once. The commands below assume a database named `dhaka_life` already exists. Keep database access with the operator and server.

```sh
export PGDATABASE=dhaka_life
python3 accounts.py init
python3 accounts.py create alpha Nadia --home Banasree --design 7
python3 accounts.py create beta Karim --home Adabar --design 10
python3 server.py start --durable
order=$(uuidgen)
DHAKA_TICKET=$(python3 accounts.py ticket alpha) python3 server.py probe --buy-tea "$order"
python3 server.py restart
DHAKA_TICKET=$(python3 accounts.py ticket beta) python3 server.py probe
DHAKA_TICKET=$(python3 accounts.py ticket alpha) python3 server.py probe --buy-tea "$order"
python3 server.py stop
```

The default world is `dhaka`. Supply the same `--world` to create, ticket and start for another world. Restart retains the world ID and storage mode. Use `start --durable` again after a stop. Each account has one character per world. [accounts.py](accounts.py) creates random single-use tickets with a two-minute lifetime and stores only their SHA-256 digests. A controller has ten seconds to authenticate before admission closes. Only that controller receives the character and receipt replies.

**Resetting a development database.** During development, edit [the current schema](Online/schema.sql) directly. After an incompatible schema change, stop every server using the database. The following command **erases all online worlds, accounts, characters and possessions** in the `dhaka` schema of `dhaka_life` and creates the current tables and starting addresses. Recreate test characters afterward. Ordinary restarts keep online data. Offline saves are independent.

```sh
PGDATABASE=dhaka_life python3 accounts.py reset --confirm-database dhaka_life
```

**What survives.** The [online store](Source/DhakaLife/OnlineStore.cpp) holds a PostgreSQL session lock per world. It checkpoints the clock and connected characters each game minute, on logout and at shutdown. Format 1 stores the completed tick, database time, character identity, home place UUID, look, needs, wallet, overdue bills, ordered inventory and purchase receipts. Login resolves the home by its registered kind and name in the current bake. Keep the UUID and update the registry when renaming a place. Missing or ambiguous homes deny login. Inventory uses catalog IDs. A purchase uses the server's milk tea price and the authenticated character's bag. The stock change, debit, item, receipt and clock commit together before acknowledgement. Reuse the request UUID to retrieve a receipt even after later purchases. A database error stops the world to prevent further writes under a lost lock.

**Downtime.** At startup, each elapsed second since the saved database timestamp adds 16 ticks. Negative elapsed time adds nothing. One game minute takes 128 ticks. Day zero starts at 08:00. The server derives elapsed midnights from the resulting clock and rebuilds the current day's schedule, weather and deliveries up to that minute. Earlier daily stock expires. Transient traffic and resident histories are reconstructed, so individual NPC journeys and wallets can differ after a restart. Disconnected characters accrue no personal needs or offline household bills. Online leases follow the M6 rent rules. Catch-up never replays a purchase. The purchase probe now walks from the Banasree spawn to the M5 counter and needs open service and stock for a new sale.

### M4 walking together

Run these commands from `Unreal/` on Mac. The [native checks](Tests/Walking.cpp) exercise movement limits, server collision with a parked car, prediction, corrections, a private map, animation and roster replacement. The [Unreal replay](test_m4.py) starts a temporary PostgreSQL cluster and dedicated server on loopback port 17779. It uses the same PostgreSQL prerequisites as M3.

```sh
./test-native.sh --m4
python3 server.py build
python3 test_m4.py
```

Nadia changes clothes and walks along Road 5 before Karim joins. Each client checks the other character's name, appearance, movement and wave. Karim leaves and rejoins with a fresh ticket. The test repeats with Unreal simulating 100 ms of delay and 10% packet loss in each direction. Each run uses three client processes in total, with at most two connected at once. The default uses the native scene and HUD with GPU output disabled. Add `--render` to draw Nadia's first run offscreen and capture `Saved/Server/Road5.png`. Rendering requires the usual Mac game assets from `./build-mac.sh`.

**Walk manually.** Use a local database initialized as in M3. The following creates two characters in a new world. Run the two walk commands in separate terminals with the same database environment. On later visits, start the world again and issue fresh tickets. Leave the database credentials with the operator. The launcher strips PostgreSQL variables before starting each client.

```sh
export PGDATABASE=dhaka_life
python3 accounts.py create alpha Nadia --world road5 --home Banasree --design 7
python3 accounts.py create beta Karim --world road5 --home Banasree --design 10
python3 server.py start --world road5 --durable
DHAKA_TICKET=$(python3 accounts.py ticket alpha --world road5) python3 server.py walk
DHAKA_TICKET=$(python3 accounts.py ticket beta --world road5) python3 server.py walk
python3 server.py stop
```

| Control | Online action |
| --- | --- |
| WASD or arrows, Control, Shift | Walk, jog, sprint |
| Q/E or right drag, wheel, C | Turn the camera, zoom, cycle shoulders |
| G while standing | Wave |
| V, K, H | Cycle outfit, fabric colour and hair colour |
| M | Open or close a private map preview |
| Z | Open or close [transport](#m7-shared-vehicles-and-public-transport) on the street |
| Esc | Leave the server |

The [server](Source/DhakaLife/DhakaServer.cpp) selects the authenticated character, spawns Banasree walkers along Road 5 and uses the home district spawn elsewhere. A reconnect returns to the district or the Road 5 pavement for leaseholders and keeps the saved look. [Movement](Source/DhakaLife/Walking.cpp) runs at 16 steps per second. Each input repeats the two previous commands. The server applies at most one per step, rejects stale commands and brakes on silence. It sends the owner an acknowledgement and a fresh list of walkers within 200 map metres. The [client](Source/DhakaLife/StreetClient.cpp) replays unacknowledged movement against local geometry and the latest nearby traffic and interpolates other players. Camera, map and prompts stay local. Online walking never loads or saves a solo or household file.

### M5 shared streets and tea

The [development database setup](#m3-accounts-and-durable-saves) includes the Road 5 counter. Use the M4 commands to create two Banasree characters and walk together. With a current package, use `python3 server.py walk --packaged` in each ticket command. Look for the pin east along Road 5, across the junction on the opposite pavement. Walk within 7.5 map metres of the door and wait for the server-confirmed purchase prompt.

| Key | Action |
| --- | --- |
| P | Show or close your phone with date, weather, energy, wallet, bag, counter status and next batch |
| R with the phone open | Rest while standing for one game minute (eight real seconds). Earn five energy on completion |
| F near a pedestrian | Greet a named resident. The server checks distance and journey state |
| T at the tong | Pack one milk tea at the displayed catalog price. Pressing again while waiting retries the same order |

The server advances one clock. Both clients sample the calendar, weather and traffic signals at its completed tick. The map and phone only stop local movement. Rest runs to a server deadline and ends without a reward on disconnect. Greetings last for the session. There are no online time skips.

[Street frames](Source/DhakaLife/Walking.cpp) select traffic within 250 map metres and named travellers within 175 map metres of each walker. Overlapping areas use the same vehicle route and resident IDs. A bus passenger stays on the service and a hired rickshaw travels with its passenger. [Clients](Source/DhakaLife/StreetClient.cpp) replace nearby entities only after receiving a complete frame. Distant trips stay on the server timetable and decorative pavement crowds remain local.

**Stock and recovery.** The Banasree guide tong shares its five milk teas with resident customers. At each full game hour a fresh batch replaces any leftovers. Calendar hours and service breaks still apply. Each world has one row per recorded batch in `dhaka.tea_batches`. A player sale commits the stock count, wallet debit, bag slot, receipt and clock together. A retry checks the character and request UUID before distance or stock, so it can retrieve a sold-out order. To reconcile a batch, subtract its receipt count for that world from `sold` for resident sales. Subtract `sold` from five for remaining cups.

**Verification.** The following checks use temporary databases and loopback. The [native test](Tests/Street.cpp) also splits the two walkers between Banasree and Gulshan and reunites them. The [Unreal replay](test_m5.py) starts before noon on a rainy day. It exercises the phone, scheduled rest, crossing Road 5, two competing final orders, a discarded success reply, an unattended delivery and reconnecting in reverse order. It records character IDs and receipts on stdout and per-tick observations in `Saved/Server/17780-m5-*.log`. By default the replay runs scene and HUD generation with GPU output disabled. Add `--render` to draw both shoppers offscreen during the sale.

```sh
./test-native.sh --m3
./test-native.sh --m5
python3 server.py build
python3 test_m5.py
./build-mac.sh --package
python3 test_m5.py --packaged
```

**Mac loopback record.** The rendered run in `m5-road5` used two packaged clients on one Mac. Nadia (`7b5b19aa-c673-482c-87ad-c83c8cb60b83`) rested with her phone open while Karim (`9fcafe48-9d16-402b-9d3c-e9e175e31c42`) walked. At matching ticks both clients agreed on the rain, 474 bus position samples and 918 signal observations. The table uses observed snapshot ticks. Each bag held only milk tea.

| Event | Tick | Nadia · Tk / cups | Karim · Tk / cups | Counter |
| --- | ---: | ---: | ---: | ---: |
| Met on Road 5 | 213951 | 2500 / 0 | 2500 / 0 | 5 |
| Karim bought first | 214139 | 2500 / 0 | 2480 / 1 | 4 |
| Nadia bought her first | 214261 | 2480 / 1 | 2480 / 1 | 3 |
| Both bought again | 214262 | 2460 / 2 | 2460 / 2 | 1 |
| Both requested the last cup | 214264 | 2440 / 3 | 2460 / 2 | 0 |
| Empty city at noon | 215056 | 2440 / 3 | 2460 / 2 | 5 |
| Karim returned after restart | 215253 | 2440 / 3 | 2460 / 2 | 5 |
| Nadia returned | 215307 | 2440 / 3 | 2460 / 2 | 5 |

The client discarded Nadia's successful reply. Repeating her request returned receipt `aa61aafa-adce-4018-9f86-d518ce07bd54` with the original sale tick 214262. Karim's last order received no receipt. Both rejoined separately at the first free pavement position (245.385, 336.396). The database recorded five sales in hour 35 and zero in hour 36.

For the [separate-computer playtest](../ROADMAP.md#first-online-playtest), use matching Development packages on an isolated test network. The helper defaults to loopback. Start the editor server directly on the test host with the M3 PostgreSQL environment including `DHAKA_LIBPQ`, setting `HOST_IP` to its private interface address. Use the same world ID as the ticket issuer. Keep database credentials on that host. Game connections are unencrypted.

```sh
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
"$ue/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/DhakaLife.uproject" \
    /Engine/Maps/Entry -server -nullrhi -nosound -unattended -NoSteam -port=7777 \
    -MULTIHOME="$HOST_IP" -DhakaDurable -DhakaWorld=road5
```

On each client, set `DHAKA_TICKET` to its own fresh ticket and run `./PlayPackaged.command "$HOST_IP:7777" -DhakaWalk -NoSteam`. The host can use `python3 server.py status` and `python3 server.py stop`. Repeat the host command for a restart.

### M6 Road 5 apartments

Use the [M4 login commands](#m4-walking-together) with matching client and server builds. The [development database setup](#m3-accounts-and-durable-saves) includes the housing tables.

Press **B** near the Banasree starting point. The gate serves flats 1A, 1B and 1C. From farther away the panel gives the distance and marks the gate when in view. Close the panel to walk. The server requires both players within eight map metres of the gate to issue or change a key.

| Control | Action with the apartment panel open |
| --- | --- |
| 1, 2, 3 | Select a flat from the street |
| L | Accept the displayed terms for an available flat at the gate |
| Enter | Enter the selected flat with your lease or guest key |
| N, then I or O | Choose a player at the gate. Give visit access with I or include decorating with O |
| K, then R | Cycle through issued keys and revoke the selected key, even if the guest is offline |
| F, T | Inside, cycle the fabrics or add and remove a bedside rug |
| J, U | Inside your own flat, store or retrieve one milk tea. The pantry holds twelve |
| Y | Pay the displayed rent from your wallet |
| B | Close the panel. Use WASD and the usual camera controls inside |
| X | Return to the pavement from the flat, with the panel open or closed |

**Lease terms.** Each character can hold one lease per world. Each flat has one leaseholder and up to six guest keys. A key stays valid while the leaseholder is away. Revocation sends a visiting guest outside immediately. Only players in the same flat see each other indoors. Disconnecting leaves the flat secured. Reconnecting starts outside.

The first two full game days are free. Each subsequent completed 24 hours adds Tk 668, up to Tk 2,004 outstanding. Time away counts, including server downtime. Payment clears all elapsed billable days, including any above the cap. There is no automatic debit or eviction. The [online store](Source/DhakaLife/OnlineStore.cpp) checks the displayed amount again when paying and commits the wallet, payment and clock together. Online characters skip the offline household bill at midnight. Current leases have no move-out or transfer action.

**Verification.** Run from `Unreal/`. These tests use isolated, temporary PostgreSQL clusters. The [native test](Tests/Homes.cpp) checks private storage, guest and decorator permissions, indoor collision, revocation, grace, a week away and payment retries. It forces a failure after a wallet debit and after a pantry removal to verify rollback. The [two-client replay](test_m6.py) gives each player one milk tea, races for 1A, visits, tries to take the owner's tea, changes the rug and revokes the key. Both players reconnect after seven simulated days. Logs appear under `Saved/Server/17781-m6-*.log`. With `--render`, the leaseholder captures the apartment panel and the visit in `Saved/Server/Flat1A.png` and `Saved/Server/Visit1A.png`. The packaged game writes these under its Mac app container.

```sh
./test-native.sh --m6
python3 server.py build
python3 test_m6.py
./build-mac.sh --package
python3 test_m6.py --packaged --render
```

### M7 shared vehicles and public transport

Start two Banasree characters with the [online walking commands](#m4-walking-together) and matching server and client builds. M7 adds `vehicles` and `fares` to the [development schema](Online/schema.sql). Use a fresh test database if you want to keep an older one. The [development reset](#m3-accounts-and-durable-saves) erases existing online data.

Press **Z** near the Road 5 apartments to see the nearest stop, destination, wallet, prices, available seats and time until the next bus. Close the panel to walk. At either end, board within ten map metres of the stop. The panel timers count real time. This first route connects Road 5 in Banasree to Hatirjheel in both directions.

| Key | Action |
| --- | --- |
| 1 | Claim the world's sedan on first use or take the driver's seat as its owner |
| 2 | Take the guest seat while the driver waits at the kerb |
| Enter | As driver, start the trip. At the destination, press again to park and let everyone out |
| X | Get out of a stopped sedan. If the driver leaves, everyone gets out |
| 3 | Hire the one-seat rickshaw from its current stand at the displayed fare |
| 4 | Board the public bus while it waits at this terminal |
| Esc | Disconnect |

**How to make the round trip.** One player presses 1. The other presses 2. Check the companion's name before pressing Enter. The driver chooses when to leave and park. The server follows a fixed street route, with no manual steering or intermediate exits. Once parked, both players can use Z and 4 to return by bus. The sedan stays at Hatirjheel until its owner returns. Only the owner can drive. Anyone at the same stop can take the open guest seat before departure.

**Service and fares.** The [bus](Source/DhakaLife/Traffic.cpp) spends two game minutes at each terminal and ten travelling, including intermediate stops for residents. A round trip takes 192 real seconds. Players and named residents share the same 36 seats. The current bus fare is Tk 10. The three shared vehicles follow the baked lanes on a schedule. They can overlap local traffic in a queue. The rickshaw quote uses route length and the current rain premium. The [server](Source/DhakaLife/OnlineStore.cpp) checks the authenticated rider, stop, destination, available seats, wallet and quoted price. It commits the debit, fare record and clock together. Reusing a paid request cannot charge the rider again.

**Leaving a trip.** If the driver disconnects en route, the sedan returns to its last committed bay and the guest steps onto that stop's pavement. Once the sedan reaches the other end, leaving the driver's seat parks it there. A guest disconnect frees just their seat. A hired rickshaw finishes its trip if the rider leaves. Fares are paid on boarding and stay paid. A server restart clears live seats and restores the owner and last committed bays. The public bus resumes from the world clock. Reconnecting uses the usual safe home spawn.

**Checks.** Run from `Unreal/`. The [native test](Tests/Transit.cpp) fills the bus around a scheduled resident, competes for the final seat, drops the driver, checks both pavements, forces fare and parking writes to fail and restarts with the vehicles parked. The [street test](Tests/Street.cpp) checks the panel, prediction, single vehicle draw and return to walking. The [Unreal replay](test_m7.py) uses disposable PostgreSQL data and loopback port 17782. It compares both clients' seats and positions, then checks the database after restart. The default replay disables GPU output. Add `--render` for offscreen rendering.

```sh
./test-native.sh --m7
./test-native.sh --m5
./build-mac.sh --package
python3 test_m7.py --packaged
```

### M8 banking, inventory and trade

Use two Banasree characters with the [online walking commands](#m4-walking-together). Use matching builds and a fresh database initialized with the [current schema](Online/schema.sql). For a disposable older database, the [development reset](#m3-accounts-and-durable-saves) erases all online worlds and characters. Restarting a current world preserves the balances, bags, receipts and stock. Offline saves are independent.

Press **I** on foot to open or close **Bag & money**. The panel stops your movement while the city continues. Your bag holds six items. Your wallet, savings, inventory and receipts are private.

| Tab | Controls |
| --- | --- |
| **1** Shops | Left and right switch between the Road 5 tong and Banasree kitchen. Close the panel and follow the pin. Within 7.5 map metres of the open door, use up and down to choose a product and Enter to buy one. **T** still buys milk tea directly at the tong. |
| **2** Bank | Left and right change the amount by Tk 1, up and down by Tk 10. Shift multiplies the step by 100. **D** deposits and **W** withdraws. Shops, fares, rent and trades use the wallet. |
| **3** Trade | Meet outdoors within 7.5 map metres. **N** cycles nearby partners. Check the name and session number, then press Enter to invite. The other player opens the trade tab with **I** and **3**. |
| **4** Receipts | Review your last six transactions, newest first. A trade has one receipt number and each participant sees their own changes and resulting wallet. |

**Agreeing on a trade.** Use up and down to pick a bag slot or no item. Left and right adjust cash by Tk 1 or Tk 100 with Shift. Each side can offer one item and one side can add cash. **E** sends the draft. Check the **Give** and **Get** lines, then press **Y** to confirm those terms. An unsent draft stays private. Each edit clears both confirmations. Press **X** to cancel. Closing the panel leaves the offer open. Walking away, entering a flat or vehicle, disconnecting or reaching 90 real seconds closes an unfinished trade.

**Settlement.** The [server](Source/DhakaLife/OnlineStore.cpp) processes requests serially under the world lock. It checks the offered slots and catalog IDs, available funds and final bag sizes again at confirmation. Two full bags can still swap items. No money or items move while an offer is pending. Both wallet changes, both bags, the clock and a single receipt commit in one PostgreSQL transaction. Completed offers cannot be confirmed again. Purchases and bank transfers use a request UUID per character. Retrying that request cannot charge twice. Rent payments identify the paid period and fares retain the boarding request.

**Reconciliation.** For each character, add receipt `delta` to the opening Tk 2,500 wallet when they are `character_id` and subtract it when they are `peer`. Savings start at zero and change by the opposite of bank deltas. Compare each `dhaka.tills` balance to the sum of receipt prices for that world and merchant. The tills cover player purchases, fares and rent. Resident wallets remain transient. Residents share the shelves, so subtract player sales from each batch's sold count to find resident sales. Tong milk tea uses [hourly batches](#m5-shared-streets-and-tea). Other products use `dhaka.shop_batches` with twice the day number as the batch, plus one for egg rice after the lunch van arrives. New shelves start at midnight.

**Checks.** Run from `Unreal/`. The [native test](Tests/Market.cpp) covers competing withdrawals within one tick, both shops, full bags, stale confirmations, expiry, cancellation, lost connections, forced write failures and a process exit just after commit. The [loopback replay](test_m8.py) uses port 17783, two clients and a disposable PostgreSQL cluster. It compares private statements and reconciles holdings after reconnecting in reverse order. Add `--render` for offscreen rendering.

```sh
./test-native.sh --m8
./test-native.sh --m5
./build-mac.sh --package
python3 test_m8.py --packaged
```

### Online city services

Use matching server and client builds. Start from the [private world guide](../docs/operations.md) for invitations, admission limits, upgrades, maintenance and recovery. A new character starts with their chosen district and Tk 2,500. Choose Banasree to start near the Road 5 gate. Press **B** to choose a vacant starting flat and review the rent.

On foot, press **P** and then **Enter**. While travelling press **P** directly. Type a command and press **Enter**. Press **Tab** to recall it, **Up** or **Down** to scroll, or **Esc** to return. Use lowercase commands. An empty command shows the service directory. Closing the phone leaves the city running.

| Command | What to try |
| --- | --- |
| `status` | Check the world, player count, maintenance message, home, unread mail and support route. |
| `nearby` | Look up a player's number in your room or on the street. |
| `work` | [Lease the second counter](../docs/business.md), hire staff, take a shift or read a statement. |
| `social` | [Add a friend](../docs/community.md), read offline mail or opt into proximity voice. Mute, block, report and appeal here. |
| `play` | [Invite a player](../docs/events.md) to cricket, carrom, badminton, a festival or dinner. Spectators can check scores. |
| `day` | [Manage food and home routines](../docs/daily.md) or pay for your meal at a shared dinner. |

All service requests use the authenticated character. Commands and messages stay private to the relevant clients. Per-controller limits allow ten actions, 32 movement packets and 25 voice packets per second with up to one second of burst credit each. The server checks location, roles and permissions. Voice starts off. When enabled, hold left Option to speak. Open services to stop transmission.

Run `./test-native.sh` with `--m9`, `--m10`, `--m11`, `--m12`, `--m13`, `--m14` or `--day`. M10 and M12 share the same cross-session tests. See [capacity and recovery results](../docs/operations.md#verification) for measured limits. The M8 wallet calculation now also includes each character's `dhaka.stall_entries.wallet`. Rampura meals use the Kitchen till with a separate batch starting at 2,000,000 plus the day.

### Native systems

[LifeTypes.h](Source/DhakaLife/LifeTypes.h) defines shared records. [Game.cpp](Source/DhakaLife/Game.cpp) coordinates local startup and frame updates. Traffic advances to each minute boundary before households advance. At midnight the city closes the resident day, replenishes shops, settles household bills and builds new schedules. [Controls.cpp](Source/DhakaLife/Controls.cpp) directs input and changes between street, map and apartment views. [Player.cpp](Source/DhakaLife/Player.cpp) handles foot movement, indoor collision and the start of vehicle transfers.

- [City.cpp](Source/DhakaLife/City.cpp) loads the city and finds routes with A*. [Population.cpp](Source/DhakaLife/Population.cpp) builds schedules and updates activity. [Commutes.cpp](Source/DhakaLife/Commutes.cpp) handles travel choices, boarding, fares and arrival times. [Residents.cpp](Source/DhakaLife/Residents.cpp) and [Social.cpp](Source/DhakaLife/Social.cpp) handle nearby behaviour and social memory.
- [Household.cpp](Source/DhakaLife/Household.cpp) manages needs, plans and upgrades. [Commerce.cpp](Source/DhakaLife/Commerce.cpp) handles the budget, bank transfers, shop stock and loyalty. Available cash is calculated from the two live plan queues.
- [Infrastructure.cpp](Source/DhakaLife/Infrastructure.cpp) pairs lunch counters with supply roads, resolves daily deliveries, and tracks apartment power and water.
- [Traffic.cpp](Source/DhakaLife/Traffic.cpp) runs the bus services and local traffic. Bus payments go through the same budget as household purchases.
- [Persistence.cpp](Source/DhakaLife/Persistence.cpp) reads and writes the versioned household save. It validates the records before applying them to the live systems.
- [Interactions.cpp](Source/DhakaLife/Interactions.cpp) handles street and inventory actions. [World.cpp](Source/DhakaLife/World.cpp) builds the scene, camera and draw lists. Visible objects nominate nearby interaction targets during scene construction.
- [Navigation.cpp](Source/DhakaLife/Navigation.cpp) builds the road mesh, directional lane paths, sidewalks and collision triangles from the same street profiles. Each street has one mesh owner even where it spans several blocks. Active road meshes respond to Unreal visibility traces. The native walker uses the same triangle outlines to stay on the bridge deck over water.
- The source graph is two-way. The game infers one lane per direction with left-hand travel and rounds vehicle turns between links. It has no authoritative one-way or turn restrictions. Bus timing, fares and saves still use the original centreline distance. Double-clicking the map projects the player onto an unobstructed sidewalk.
- [Road.ush](Road.ush) uses signed width and length in UV1 to distinguish paving and divided streets. Vertex red and green encode junction setbacks in hundredths of a world unit. Pedestrian routes cross intervening arms at the setback plus 0.25, clipped on short links. Only sufficiently long, wide approaches get zebra paint.
- [Stage.cpp](Source/DhakaLife/Stage.cpp) builds instanced scenery, caches geometry and submits characters to Unreal’s skeletal mesh renderer. The G3 `M_Cast` material uses vertex colours and surface IDs in UV0. The earlier `M_Person` material uses two cloth dye masks in UV0.
- [Interface.cpp](Source/DhakaLife/Interface.cpp) defines the controls and overlays. [Hud.cpp](Source/DhakaLife/Hud.cpp) sends input and draws them through Unreal Canvas.
- [DhakaMode.cpp](Source/DhakaLife/DhakaMode.cpp) owns Unreal cameras, atmosphere, time-of-day lighting, audio and the game lifecycle.

[prepare.py](prepare.py) runs the baker and stages credits, lettering and converted audio from [Data/Media](Data/Media). Keep [model credits](../MODEL_CREDITS.md) and the [data attribution](../ATTRIBUTION.txt) with distributions.

The native version uses its own HUD, kinematic vehicle motion, simplified collision and Unreal Animation Blueprints. It has been tested on macOS only.

