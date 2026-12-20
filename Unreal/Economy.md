# Household economy

Press **K** or click the wallet to check cash, savings, money set aside for plans and the last seven days of cash flow. Today counts as one of the seven days. The game runs offline. [Economy.h](Source/DhakaLife/Economy.h) holds the reference figures and conversions below. All amounts use Bangladeshi taka.

## Work

Two Dhaka job advertisements give examples of monthly pay. The game prorates each over 26 eight-hour days and rounds each completed job to whole taka. These are estimates for short jobs based on advertised full-time salaries.

- A [Panthapath design and video editing vacancy, 8 December 2026](https://bdjobs.com/h/details/1534743?ln=1) listed Tk 25,000–30,000 a month. Seven skill levels span this range. A 150-minute commission pays Tk 300–361. Finishing with food or energy below 12 halves the payout.
- An [Aftabnagar warehouse packing vacancy, 13 December 2026](https://bdjobs.com/h/details/1566903?ln=1) listed Tk 10,000–12,000 a month. The mill uses the midpoint of Tk 11,000, or Tk 53 per hour.

With autonomy on, free housemates look for work from 07:00 to 19:00 when available cash falls below two days of bills. They share one desk and prioritize sleep and food.

## Solo courier and tea stall

These are game settings. Deliveries pay Tk 50 plus Tk 1 per five straight-line metres up to Tk 200 extra, plus Tk 10 for each courier level above one. Cancelled and expired parcels pay nothing.

A stall leases a spot at a tea counter for Tk 60 per calendar day, paid in advance. A kettle costs Tk 280. The grocer supplies ten cups for Tk 100 and the wholesaler supplies thirty for Tk 240. Storage holds sixty cups. Staff try a sale every 10, 20 or 30 minutes at prices of Tk 15, 20 or 25 respectively and earn Tk 4 per sale. You keep the full price when serving in person. The stall and employee share stock. Nearby adult buyers are simulated from district profiles, subject to wallet, inventory and daily snack limits. The host shop keeps its own retail stock. During a cricket tournament, staffed stalls within 320 metres of the host club check for customers twice as often. Each sale still needs stock and a paying buyer.

## Daily bills

The [Anker Dhaka City benchmark](https://static1.squarespace.com/static/63e128dff6c16159094155ea/t/661beee4b53b901d1d7c1896/1713106663831/Dhaka_Living_Wage_Benchmark_Report.pdf#page=47) estimated Tk 11,000 for housing including utilities and Tk 7,916 for food for a family of four in a monthly budget of Tk 25,990. Its [2025 update, Table 1](https://static1.squarespace.com/static/63e128dff6c16159094155ea/t/6959673696803262ffdc6c6f/1767466806982/2025%2BUpdate%2BReport_Bangladesh_Dhaka%2Band%2BSatellite%2BCities.pdf) estimated Tk 48,022 for the family.

The game scales both components by 48,022 / 25,990, keeps one apartment and uses half the food budget for two people. Each component is multiplied by 12 / 365 and rounded. That gives **Tk 668 for housing and utilities plus Tk 240 for the pantry per day**. This is a model based on the Dhaka City benchmark. The apartment has no separate location-specific rent survey.

At midnight, Tk 908 is due for the day just ended at the standard rate. New solo rentals add Tk 100 for Furnished or Tk 200 for Premium. Prepaying three nights costs 90% of the rent rounded down to whole taka and leaves daily pantry charges unchanged. The game uses available wallet cash, protects reservations and leaves savings in the bank. Any unpaid amount carries forward without interest. Earnings, withdrawals and released reservations pay it down automatically. Transfers between accounts have no effect on net income. Old saves begin with empty statements and no retroactive bills.

Home cooking uses pantry ingredients. Café meals, deliveries and other purchases are extra. The [catalog](Data/City/catalog.json) keeps the [existing menu and retail price references](Data/City/ATTRIBUTION.txt). The Tk 15 delivery fee, salon and rickshaw prices, home upgrades and starting cash are game settings.

## Buses

- The [22 September 2026 government gazette, page 5](https://www.dpp.gov.bd/upload_file/gazettes/63325_53823.pdf#page=5) gives the Dhaka city diesel bus tariff of Tk 2.70 per passenger-km and Tk 10 minimum. The game rounds each ticket to the nearest taka.
- The [December 2026 fuel announcement](https://www.dhakatribune.com/bangladesh/power-energy/426171/fuel-prices-remain-unchanged-for-december) sets diesel at Tk 135 per litre. The simulation assumes 4 km/litre and 15 km/h. For two crew members it uses the [2025 Dhaka government temporary work rate](https://bdnews24.com/bangladesh/010d0fd86fce) of Tk 800 per day as a proxy.
- Launching a service costs one crew day plus diesel for a return trip. This is a game fee for participating in an existing service. The household receives 20% of each positive operating margin. The operator bears losses. The game accrues fractional taka until it can pay a whole taka.
- Each household bus has 36 seats. A named resident pays once on boarding for the distance to their chosen stop. Waiting, walking and unsuccessful fare negotiations cost nothing. Unoccupied services earn nothing. Ambient buses have separate, anonymous loads and never earn household income.
- At the terminal, the operator totals paid resident fares and deducts the fuel and crew cost of occupied seats. A passenger travelling 2 km bears 2/36 of the cost of running the bus for 1 km. The operator covers empty seats. This allocation and the household share are gameplay assumptions.
