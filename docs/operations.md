# Running a private Dhaka Life world

**Release state — private rehearsal.** The Linux host accepts invited players over Tailscale. One packaged Mac player has been verified against Linux. The separate Unreal loopback rehearsal tested two staged clients on one Mac. The 32-player result is a native simulation measurement. There is no certified public capacity. Neither game protocol encrypts tickets or voice on its own. Keep remote traffic on Tailscale and PostgreSQL on the host.

## Private Linux world

Open [PlayOnline.command](../Unreal/PlayOnline.command) with Tailscale connected. Complete the Tailscale SSH check if prompted. The operator launcher obtains a new single-use ticket and starts the packaged game on the Banasree pavement. The regular launchers remain offline. The launcher reads one line in the ignored file `Unreal/Saved/OnlineHost` containing the host's Tailscale IPv4 address, SSH username and character login, separated by spaces. Keep this file local. Players should never receive operator SSH or database access.

The host runs the same C++ simulation, street snapshots and PostgreSQL store as the Unreal test host. The [Linux server](../Unreal/Linux/Server.cpp) uses framed TCP on port 7777 bound to the Tailscale address and interface. The client needs the native protocol introduced with this server. Old Unreal UDP clients cannot join this service. Admission is limited to two invited characters. The initial deployment has one invitation. The database uses a user-private Unix socket with TCP disabled.

### Operator checks

Run these on the Linux host as the deployment user. The systemd user services are enabled with login lingering. The game waits for a ready database. Restarting the database through systemd first stops the game so it can checkpoint. Check player count and drain before interrupting a session.

```sh
cd ~/.local/share/dhaka-life/game
set -a
. ../env
set +a
systemctl --user status dhaka-life dhaka-postgres --no-pager
python3 server.py status
python3 recovery.py reconcile
python3 recovery.py backup ../backups
journalctl --user -u dhaka-life -n 20
```

Use `systemctl --user restart dhaka-life` for a game update and `systemctl --user restart dhaka-postgres` for an ordered restart of both services. Use `systemctl --user stop dhaka-life` to shut down the world. The `server.py` lifecycle commands below apply to the local Unreal test host. For disaster recovery the game role has no permission to create databases. Run the restore as the cluster administrator in an isolated cluster. Keep protected copies of snapshots elsewhere. The deployment has manual on-host backups only.

### Build and verify

On Ubuntu 24.04 use a C++20 compiler, make, zlib headers and PostgreSQL 16. The service files expect Ubuntu packages `postgresql-16 postgresql-client-16 libpq5 libpq-dev` extracted with `dpkg-deb -x` under `~/.local/share/dhaka-life/pg`. Refresh these private packages when updating PostgreSQL. Replicate the contents of `Unreal/Linux`, `Source/DhakaLife`, `Online/schema.sql`, `Data/City/places.json`, `Content/Runtime/Dhaka.dhk` and operator Python scripts under `~/.local/share/dhaka-life/game`. Use the same bake and revision as the staged Mac client.

```sh
cd ~/.local/share/dhaka-life/game
make -j2 -f Linux/Makefile PG_INCLUDE="$PWD/../pg/usr/include/postgresql"
# First installation only. Review the initial account and support name first.
bash Linux/bootstrap.sh
systemctl --user enable --now dhaka-life
```

On the operator Mac, run `python3 Linux/test_connection.py` from `Unreal/` while signed out to check login, street data, phone replies and rejection of a used ticket. Run `./PlayOnline.command -DhakaProbe -DhakaWalkTest=3 -RenderOffscreen -nosound -unattended -stdout` to verify input acknowledgements with the packaged renderer.

## Local Unreal rehearsal

Work in `Unreal/` with the [M3 PostgreSQL environment](../Unreal/README.md#m3-accounts-and-durable-saves), current bake and matching editor and game binaries. The examples assume a new, empty dedicated database and a staffed support desk. Replace the example support text with the actual route for your players. An existing M8 deployment should use the upgrade rehearsal below.

```sh
python3 accounts.py init
python3 accounts.py create nadia Nadia --home Banasree
python3 accounts.py create karim Karim --home Banasree
python3 release.py configure invited --capacity 2 --support 'Playtest desk' --notice 'Welcome to Road 5'
python3 release.py invite nadia
python3 release.py invite karim
python3 server.py start --durable
python3 server.py status
```

Use a separate terminal per player on loopback. An operator issues one short-lived ticket for each session. Never share the database environment with another computer. For the two-machine check see [private network instructions](../Unreal/README.md#m5-shared-streets-and-tea).

```sh
DHAKA_TICKET=$(python3 accounts.py ticket nadia) python3 server.py walk --packaged
```

A world without a release row is a development world. It still requires a ticket. Configure the release **before** issuing tickets. Invited mode requires both a world-specific invitation and an unexpired ticket. At capacity, on suspension or during maintenance, admission fails and the presented ticket is spent. Issue a fresh ticket after resolving the problem. Changing capacity does not evict players.

Start on the Banasree pavement. Use **B** at the gate, choose a vacant flat and review its terms before pressing **L**. The three Road 5 units are the first playable homes. Use **P**, then **Enter**, for [city services](../Unreal/README.md#online-city-services). Type `work` to see shift and lease terms. Press **Z** on the street for the sedan, rickshaw and bus. Check the support contact and any maintenance message with `status`.

## Support and maintenance

Use the [moderator guide](community.md) for reports, scoped roles, review, reversals and appeals. Operators should verify ownership through the established support channel before recovering an account. The following command invalidates unused tickets, advances the character's session generation and issues one replacement ticket. It leaves ownership, receipts and moderation records intact. Use a non-sensitive case reference as the reason. The database logs the operator and time.

```sh
DHAKA_TICKET=$(python3 release.py recover nadia --verified-reason 'Verified case 42')
```

Wait until the old session disappears from the roster before using the replacement. The server checks for revocations about once per second. The recovery command does not lift suspensions.

To drain the world, change the admission mode first. Connected players receive the changed notice and can finish their current activity. Check the instance, last tick, checkpoint time and connected count in `server.py status`. Once the count reaches zero, stop, reconcile and take a final backup.

```sh
python3 release.py configure maintenance --support 'Playtest desk' --notice 'Restart soon. Please sign out.'
python3 server.py status
python3 server.py stop
python3 recovery.py reconcile
python3 recovery.py backup "$BACKUP_DIR"
```

## Backups and rollback

Set `BACKUP_DIR` to a private, durable location outside the game tree. To automate snapshots, supervise `python3 recovery.py backup "$BACKUP_DIR" --every 900`. It takes the first snapshot immediately, then waits 900 seconds after each completed dump. Monitor exit status, backup age and available space. Keep an independent protected copy. Archives contain account data, messages and reports. No background service is installed by the game.

Only restore trusted operator archives. Each backup has an archive and a checksum manifest in a new directory. The checksum detects accidental corruption. The restore creates a new database on the configured PostgreSQL cluster, prints its name, leaves the source untouched and places configured releases in maintenance. It excludes all ticket data. Use an isolated rehearsal cluster for a deployment rehearsal.

```sh
python3 recovery.py restore "$SNAPSHOT"
# In a separate shell set PGDATABASE to the printed dhaka_restore_... name.
python3 recovery.py reconcile
```

For an M8 archive, run `python3 recovery.py upgrade-m8` in the stopped **restored** database before reconciliation. The upgrade applies the additive part of [the single schema](../Unreal/Online/schema.sql) transactionally. Configure maintenance or invited mode before starting that world. Keep the original database and previous binaries together. Never reset the source database to perform an upgrade.

1. Start the candidate privately. Compare identities, lease and key access, pantry, stall staff and books, contacts, mail, events, receipts, bags and parking against the pre-maintenance record. Run the [first online playtest](../ROADMAP.md#first-online-playtest) and [ordinary day](../ROADMAP.md#first-playable-milestone) with new and returning players.
2. Stop admissions for stale status, repeated missed 62.5 ms ticks, failed writes, inconsistent stock, duplicated rewards, missing records, broken communication boundaries, an overdue backup or missing moderator coverage. Preserve logs and the affected database.
3. On a failed upgrade before admission, shut down the candidate and restart the previous binary with the untouched original. After new writes, identify all receipts and other changes since the snapshot, reconcile them before switching and record any accepted loss. Never let two servers write divergent copies of the same world.
4. Reopen invited mode with a fresh notice after the checks pass. A public release still requires separate-computer tests, verified transport protection, staffed moderation and support, backup restoration, rollback and a measured client limit. The operator tool refuses public admission without an operator release record. This checkout contains no such approval.

For a reviewed release, the operator supplies a JSON file with `--evidence` on the public configuration command. The server build identifier must match `server.py status`. The fields `world`, `build` and `packaged_players` identify the tested world, binary and group size. The operator records successful checks in `invited_playtest`, `separate_machines`, `ordinary_day`, `backup_restore`, `rollback`, `moderator_coverage` and `protected_transport`. These are boolean attestations by the operator. The tool independently checks the local build, capacity, prior invitations, staff role and ledger reconciliation. It cannot verify the human checks or secure the connection. Changing admission mode never opens network ports or creates public accounts. Tickets are still required.

## Verification

The following commands use temporary PostgreSQL clusters and the baked city. The packaged checks use two local clients. The rendered test requests 1152 × 720, M4, offscreen rendering and a 30 fps cap. No test requests microphone access.

```sh
./test-native.sh --m13
./test-native.sh --m14
./test-native.sh --day
python3 test_schema.py
./build-mac.sh --package
python3 test_m5.py --packaged
python3 test_m14.py --render
```

The [recovery test](../Unreal/test_m14.py) upgraded an existing character from the M8 schema, restored a separate rollback copy and invalidated an active session and an unused ticket. It killed the native server during a sale after the wallet and bag writes, while PostgreSQL was waiting for the till lock. The transaction rolled back. A retry committed before process exit, and replaying the same request after restart returned the original receipt. A deliberately duplicated item failed reconciliation.

| Recovery point | Elapsed through successful login or retry | Committed sales missing | Wallet and savings total |
| --- | ---: | ---: | ---: |
| Interrupted sale, then retry | 1.16 s | 0 | Tk 9,460 |
| Earlier backup | 1.59 s | 1 | Tk 9,480 |
| Latest backup | 1.63 s | 0 | Tk 9,460 |

The earlier snapshot predates a Tk 20 tea purchase and account recovery. Its missing purchase is expected. The latest snapshot restored both sales. Timings cover a tiny four-character fixture on local storage. Reconciliation checks wallets, savings, merchant tills, franchise cash and cups, item counts across bags, pantries and meals, and the lower bound on shelf debits from player receipts.

## Capacity on this Mac

Apple M4, 10 CPU cores, 16 GB RAM, macOS 27.3.1, PostgreSQL 18 and Unreal Engine 5.9. [Native test source](../Unreal/Tests/Capacity.cpp) and [results](online-capacity.jsonl). Each short run exercised 512 fixed ticks with walking inputs, local street frames and PostgreSQL checkpoints. The long run advances a full 24 game hours as quickly as possible. It exercises day rollover, with two players connected. It is not a 24-hour wall-clock soak.

The native test excludes Unreal rendering, networking, actor replication and the cost of external players. Its street bandwidth estimate counts serialized environment fields only. Native rejoin timing covers authenticated server-side reconstruction. Compare it separately with launching real clients.

| Layout | Players | Tick p95 | Slowest tick | Checkpoint p95 | Peak RSS | Street estimate per player |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Empty city | 0 | 0.32 ms | 2.98 ms | 0.20 ms | 342 MiB | 0.0 kB/s |
| Road 5 | 2 | 0.44 ms | 3.33 ms | 0.37 ms | 342 MiB | 13.9 kB/s |
| Spread out | 2 | 0.62 ms | 3.70 ms | 0.54 ms | 342 MiB | 12.5 kB/s |
| Road 5 | 3 | 0.46 ms | 3.50 ms | 0.52 ms | 342 MiB | 14.1 kB/s |
| Spread out | 3 | 0.78 ms | 3.94 ms | 0.66 ms | 342 MiB | 12.6 kB/s |
| Road 5 | 4 | 0.48 ms | 3.79 ms | 0.52 ms | 342 MiB | 14.0 kB/s |
| Spread out | 4 | 1.05 ms | 4.42 ms | 0.76 ms | 342 MiB | 15.2 kB/s |
| Road 5 | 16 | 0.87 ms | 4.82 ms | 1.39 ms | 343 MiB | 14.0 kB/s |
| Spread out | 16 | 3.85 ms | 8.10 ms | 1.52 ms | 343 MiB | 10.7 kB/s |
| Road 5 | 32 | 1.61 ms | 7.63 ms | 2.44 ms | 344 MiB | 15.9 kB/s |
| Spread out | 32 | 12.77 ms | 25.78 ms | 2.82 ms | 347 MiB | 13.1 kB/s |
| Road 5, full day | 2 | 0.63 ms | 40.30 ms | 2.40 ms | 342 MiB | 4.2 kB/s |

No measured native step exceeded 62.5 ms. The largest short run had 32 simulated players. With players spread across districts the server spent more time building distinct views. The two-player full day completed 184,320 ticks and one midnight rollover. These results do not establish a public player limit.

### Packaged loopback measurements

Two clients ran on the same Mac as the editor server. [The rehearsal](../Unreal/test_m14.py) exercised the phone, established mutual contacts, left an invitation unread, scheduled dinner at the Rampura kitchen and claimed 1A. Maintenance stopped new admissions while both clients remained connected. They rejoined after restart and retrieved the saved state. The recipient then opened the invitation. No microphones were used.

| Measurement | Initial visit | After restart |
| --- | ---: | ---: |
| Launch both clients to two authenticated arrivals | 4.57 s | 1.26 s |
| Median traffic per connection, both directions | 22.1 kB/s | 19.6 kB/s |
| Highest reported server update p95 | 5.37 ms | 22.71 ms |
| Largest reported checkpoint | 0.65 ms | 3.68 ms |
| Peak sampled server memory | 1,706 MiB | 1,717 MiB |
| Slower client frame p95 | 33.36 ms | 33.37 ms |

These are short samples confined to Road 5. Server updates include street publication and exclude the status file write. The status file reports a p95 over the updates since the previous report, plus the last completed checkpoint. The client recorded frame deltas after two seconds of warm-up. The frame cap limits the interpretation of these numbers. Reconnect timing starts after the server is ready and excludes maintenance downtime.

The separate [rainy tea replay](../Unreal/test_m5.py) ran with rendering disabled. Both clients agreed on 467 shared bus observations and 877 traffic signal observations. Five receipts covered the five cups, including a retried request. Karim had three teas and Tk 2,440, Nadia had two and Tk 2,460. The unoccupied city replenished the counter and both rejoined in reverse order with their purchases intact.
