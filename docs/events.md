# Shared events on Road 5

Open the online phone with **P**, press **Enter** and type `play`. Use **Enter** to send, **Tab** to recall a command and the arrow keys to scroll. Scores refresh on request. **Esc** closes city services. Closing the phone leaves a match running.

## Play a match

1. Walk to the Banasree tea counter on Road 5. Both players need to be outdoors, on foot and within 50 map metres when the match starts. Type `nearby` to find the other player's session number.
2. Send `play cricket 2` to session 2. Try `play carrom 2` or `play badminton 2` for the other games. Check `play list` for event numbers. For event 8 the guest types `play accept 8`. Either player can decline or withdraw with `play leave 8`.
3. Type `play watch 8` for the current round and score. Both players submit a lane. For example, `play shot 8 1 3` means event 8, round 1, right lane. Lanes 1, 2 and 3 are left, centre and right. The first submitted choice locks until the other player commits. A stale round cannot score again.
4. The host attacks on odd rounds and defends on even rounds. The defender tries to guess the attacker's lane. Both choices stay private. Check the score and submit the next round until the server reports the result.

| Game | If the lanes differ | If the lanes match | Finish |
| --- | --- | --- | --- |
| Cricket and cup | Attacker scores four runs on either side or two in the centre | Dot ball | Six balls, three per player |
| Carrom | Attacker pockets one coin | Blocked pocket | Six strikes, three per player |
| Badminton | Attacker wins the rally | Defender wins the rally | First to three points |

A tie after six turns is a draw. These are short, turn-based phone games. Solo sports controls stay unchanged. No player can submit a score, adjust the clock or earn money by replaying a result.

## Watch or leave

Anyone can find live games with `play list`. Walk to the venue and use `play watch 8` to see event 8 in progress. The final score stays visible to nearby spectators until the scheduled end. The first spectator at a Road 5 match attracts one potential resident customer to the [staffed stall](../Unreal/Source/DhakaLife/Business.inc). At most one crowd sale goes through per city minute, subject to staffing, available tea and eligible buyers. Spectators can travel immediately. They have no slot to release and cannot end the match.

The first player to leave a live game, disconnect, enter a flat, board a vehicle or walk out of range forfeits. The server checks presence each city minute and when processing match commands. If both are absent together, including after an abrupt server exit, the game is abandoned. An unfinished game times out without a winner. Casual games have an hour from invitation. The tournament follows its calendar window. One row in `dhaka.events` records the final score and outcome. Results remain available to the players by event number.

Use `social mute 2`, `social block 2` or `social report 2 reason` for session 2. Muting or blocking prevents new invitations and cancels open events between the pair at the next check.

## Make plans

Use `play calendar` for city dates, times and meeting points. Invite a nearby player by session number, or a mutual friend by the private number in `social friends`. For example, `play dinner c8 rampura` works even while that friend is away. The invitee checks `play list` and accepts by event number. To see earlier invitations, use the page command at the bottom of the list. Accepted plans survive logout and restart. A player cannot accept overlapping plans.

- `play cup 2` schedules a cricket match at the next [city tournament](../Unreal/Source/DhakaLife/Culture.cpp). Both players must reach the listed ground during the event. It starts automatically when both are present.
- `play festival 2` uses the next festival's venue, or the Banasree district pin for citywide celebrations. Meet within 320 map metres of the marked venue.
- `play dinner 2` arranges a meeting from 19:00 to 20:00 by the Road 5 tong. Use `play dinner 2 rampura` for the Rampura kitchen. The server records each person's first arrival within 50 map metres during this hour. Both must be present together to count as met. Check `play watch 8` for the arrival times of event 8.

For dinner, use `day` to check the meal price. Approach within 7.5 map metres of the counter together. Each diner orders separately with `day dinner 8 PRICE`, replacing 8 with the event number and PRICE with the quoted taka amount.

## Check the implementation

From the repository root run `./Unreal/test-native.sh --m11` with the [M3 prerequisites](../Unreal/README.md#m3-accounts-and-durable-saves). The [native scenario](../Unreal/Tests/Events.cpp) uses the city services dispatcher and a [temporary PostgreSQL world](../Unreal/test_m11.py). It advances the simulation during spectator travel. For the later calendar dates the harness moves the isolated checkpoint directly to each scheduled start.

For a separate client playtest, use three development characters. Have one lease the stall and hire a resident before play. Join the third only after the first ball. Compare the spectator's score with both phones, request it twice and check the stall statement for a single crowd sale. Take the sedan away while the two players finish. Repeat with a player disconnect, then rejoin and compare the final result by event number.
