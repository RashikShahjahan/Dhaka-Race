# Meals and home routines online

Type `day` in the online phone. It shows your food, energy, hygiene, wallet, bag and current dinner menus. In your own Road 5 flat it also lists your private pantry. The numbers beside items are current slots. Check them again after moving or eating an item.

## Morning and groceries

Buy food at the Road 5 tong or Banasree kitchen using the existing market controls. Bring it inside your leased flat.

| Command | Effect |
| --- | --- |
| `day store 1` | Move the food or drink in bag slot 1 to the pantry. |
| `day take 1` | Move pantry slot 1 to the bag. |
| `day breakfast 1` | Eat or drink bag slot 1 at home. |
| `day eat 1` | Eat or drink bag slot 1 wherever you are. |
| `day wash` | Start a 25-minute shower in your flat. |
| `day sleep` | Start seven hours of sleep in your flat. |
| `day stop` | Cancel your current routine. |
| `day meals` | Read your eight latest meals and dinner bills. |

The pantry holds twelve items. The existing tea shortcuts still move milk tea, including when other items share the pantry. A guest key grants no access to the pantry or the owner's home routines.

The shared clock keeps running. At eight real seconds per game minute a shower takes about three minutes and twenty seconds, and sleep takes 56 minutes. Type `day` to check progress. Leaving the flat, disconnecting or restarting the server cancels an unfinished routine. Completed changes to needs are saved at the regular world checkpoint.

## Meet for dinner

Use `nearby` to find a session number, then invite the other player with `play dinner 2` for Road 5 or `play dinner 2 rampura` for the Rampura kitchen. Replace 2 with their number. The other player uses `play list` and `play accept 3` for booking 3. See [the events guide](events.md) for calendar and contact options.

During the 19:00–20:00 booking, stand together within 7.5 metres of the counter. Use `day` to check the price and stock. Each diner enters their own order using the booking number and price. For example, `day dinner 3 330` accepts a Tk 330 meal on booking 3. Both players must still be present. One player cannot spend the other's money. Repeating the order returns the previous charge without serving a second plate.

Each dinner consumes one item at the counter, updates the diner’s needs and writes a receipt in the same transaction. The kitchen in Rampura uses a separate daily stock batch. The Road 5 snack comes from the same shelf used for regular purchases. The meeting records each player's arrival. The menu and bill are interactive through the phone. There is no separate seated dining animation.

## Native check

Run `./Unreal/test-native.sh --day` with the same PostgreSQL and Xcode setup as the other durable-world tests. The private fixture buys groceries, mixes food and tea in the pantry, denies guest access, showers, eats breakfast, cancels a sleep on exit, orders dinner in Rampura, sleeps through midnight and checks possessions after restart. It then rejects a meal write to test rollback and orders together at the Road 5 tong the following evening.

The test compares paid receipts against pantry, bag and consumed items. It also reconciles till and wallet balances. It directly positions both players and advances simulation minutes, so the walking route, rendered client and a full ordinary day on separate machines still need playtesting.
