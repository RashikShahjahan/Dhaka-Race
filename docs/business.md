# Road 5 tea stall

Each durable world has one leasable counter beside the public Road 5 tong. The two counters have separate stock and prices. Use the online phone and type `work` to see terms, the current price, stock and your options.

## Open the counter

Stand at the tong and enter `work lease 500`. Tk 500 leaves your wallet. Tk 80 covers today’s rent, Tk 120 buys twelve cups of supplies and Tk 300 stays in your till. Tomorrow is a grace day. The counter then closes, retaining your lease, cash and stock with no further bills. Use `work renew 80` after expiry to pay from the till for the same terms. This first address has no transfer or surrender option.

- `work price 25` sets a price from Tk 10 to Tk 40. Customers enter `work buy 25` at the tong to accept the displayed price. The server checks their wallet, bag, location and the counter before charging them. The owner can serve player orders in person without hiring.
- `work till 300` moves the difference between the current till and Tk 300 to or from your wallet. The server protects money reserved for payroll.
- `work order` prepays Tk 64 for eight cups at the next noon. The shelf holds 32 cups. Only one pack travels at a time. If the Banasree kitchen approach floods, the driver retries every 30 game minutes and takes a detour at 16:00.

## Staff and sales

Shifts must fit between 08:00 and 22:00. A single worker can be on duty. The till must hold Tk 60 for wages.

- `work hire` starts a named resident’s six-hour shift for Tk 60. They keep serving while the owner is away. Scheduled sales run every half hour when stock and an eligible buyer are available. A Road 5 match crowd can bring one extra buyer per minute. Customers pay from simulated wallets and drink at the counter.
- Use `nearby` to find another player's number. `work hire 2` offers player 2 a one-hour shift at Tk 1 per minute. Ask them to open `work` and enter `work accept` at the tong within 15 game minutes. Stay near the counter. Leaving or disconnecting ends the shift at the last credited minute. `work pay` shows attendance and earnings.

The owner can read `work statement` or `work statement 2` for a particular day. Cash profit includes sales less rent, supply purchases and payroll. Owner transfers affect the till only. Totals cover the full day. The display includes up to six shifts and 24 recent entries. The database keeps the full journal in `dhaka.stall_entries`.

## Recovery check

Run `./Unreal/test-native.sh --m9` with PostgreSQL and Xcode installed. It uses a private temporary cluster. The test advances the server clock directly to the first flooded noon in the bake. It verifies a sale without connected players, delayed replenishment, rejected orders, stock exhaustion, player attendance, cash reconciliation and renewal after a week away.

The test forces the wage journal write to fail, restarts and exits immediately after the recovered payment commits. A second restart verifies the wage was paid once. The shift closure, wallet credit and till debit share that commit. The owner’s day-two statement in this fixture showed Tk 325 in sales, Tk 184 in supplies, Tk 80 in rent and Tk 60 in wages. Cash profit was Tk 1.

The check exercises native server methods and PostgreSQL. It does not exercise the phone in a rendered client. Resident service is scheduled from local profiles without animating a clerk at the stall. Resident wallets follow the city’s transient simulation. The server restores today’s stall transactions on boot and keeps the complete durable record of sales and wages.
