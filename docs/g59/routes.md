# Observer guide · Normal controls

[Record one trip](observe.html) · [Controls](../../Unreal/README.md#getting-around)

Do the [unlabelled review](player/review.html) first. Keep this guide, the build label, route codes, technical notes and key off the player's screen. Get permission to record anonymous notes. Use the eight-character review code, no names or contact details. Let people stop or say “unsure”. Take breaks. Record each attempt, including abandoned ones, before restarting.

## Start on the review Mac

Open a terminal in `Unreal`. Run **one command at a time**, then quit the game normally before the next. This machine has the helper and both signed games. Each invocation checks the package and creates a separate solo save in a new `review-*` user folder. Keep the path printed by the launcher private. It does not load your usual character. If the creator appears or the weather or start is wrong, stop and log a setup failure.

```sh
python3 -B review-g59.py 58 home day M4
python3 -B review-g59.py 58 home rain M4
python3 -B review-g59.py 58 turn day M4
python3 -B review-g59.py 58 turn rain M4
```

Repeat the four tasks with `35` in place of `58` for the G47 rebuild of G35. Alternate which build goes first across participants and record run order. Keep the same profile on both sides. Use `High` in place of `M4` for a separate matched session. Start each home pair dry so the player can meet someone before the rain. Reverse the Johnson weather order across participants. One build alone can describe difficulties but cannot establish whether navigation got worse.

Use ordinary solo controls with the usual HUD and prompts. The blind clips are a different task. Explain controls without demonstrating the path. WASD moves, drag turns, scroll zooms, C cycles the shoulder, tap E to interact, T to talk and Escape to close a panel. F boards or parks the sedan. W accelerates, A/D steer, S brakes or reverses. Space pauses. Keep normal speed and pause while speaking. Record any Maps, tracking, home shortcut or help. A shortcut cannot count as an unaided return.

## Read one goal at a time

1. **At home** — “Leave the flat and show me how you would recognise your gate from outside.” Time the exit. Ask them to look back. If needed, the observer can explain tapping E at the door, lift landing or gate. Count help.
2. **On foot** — “Find Shital Tea House. Tell me when you think you've found it.” Wait for a choice before asking for reasons. Then “Buy a cup of tea.” Check the actual purchase, including the Tk 20 charge. Enter with E and interact at the counter or a table. Note wrong shops and lost prompts separately.
3. **On the way** — During the dry walk, have them stop and greet a nearby resident. Privately note the game identity using T or a click, the meeting point and visible features. In rain ask “Do you see anyone you met on the earlier walk? Point them out before you check. Unsure is fine.” Allow time to look beyond the first umbrella. Record the choice first, then verify by interaction or resident details. A label-assisted choice is assisted. Record wrong identities as mix-ups. If the same person cannot be verified or never appears, mark unverified. Do not infer identity from a matching outfit. Keep this result separate from finding tea.
4. **Drive back** — “Find your sedan, drive along Road 5 past the junction, come back, park, then walk through your gate and return to the flat.” Start the drive timer at boarding. Record parking, the gate choice and the final entry. Repeat the full walk, purchase, drive and return in rain. If weather changes mid-task note the affected legs.
5. **At the separate turn start** — “Take the turn into the shopping lane, reach the far end of this block, then turn around and find the approach where we began.” Let the player choose the turn before giving directions. Repeat dry and wet. The observer's [reference path](../../Unreal/Tests/Banasree.cpp) starts on Johnson Road at (1163, 9660), crosses at (1163, 9693), follows the lane to (1118, 9693), then reverses. About 33 m to the turn and 45 m along the block. Record the outward turn and return independently. A different walkable path to the goal can succeed.

After each run ask what helped, what was confused with what, whose clothes felt right or wrong and whether the spoken Bangla, prompts or shop signs sounded or read naturally. Capture the player's wording without personal details. Time face and sign occlusion separately. Record shoulder, direction, time, stalls, requests for help, exact hints, missed turns and obstacles on the [observation form](observe.html). **Download observation** once per trip and check the filename before reloading. Use a new run number for each attempt.

## G58 follow-up walks

Use `python3 -B review-g59.py 58 s11 day M4` and substitute each code below. Keep these separate from the core comparison. Split them across people if needed. Ask for an ordinary walk about 24 m ahead and back to the start. Let players steer around obstructions. At boundary starts ask them to cross the next stretch (about 26 m) and look back before returning. Log detours, steps into traffic, obstructions and what changed in each direction. Repeat in rain and record any untried condition as pending.

| Codes | Observer checks from [G58](../g58/README.md#earlier-return-failures) |
| --- | --- |
| s11, s14, s16, s18 | Sadarghat 107057, left at 11/14/16/18 m near the rickshaw |
| u36, u43 | Uttara 114431, left at 36/43 m near the palm |
| p12 | Purbachal 87117, left at 12 m near the rickshaw |
| r12, r37 | Right-side asphalt starts on 87117 at 12 m and 86881 at 37 m |
| b5 | Satarkul to Aftabnagar, quiet morning link 109442 |
| b16 | Dhaka Uddyan to Mohammadpur, tree sightline on 22975 |
| b19 | New Market to Elephant Road, view under the awning on the way back along 7108 |

The seven left starts retain the original 0.32 offset. Never omit the palm or rickshaws. The earlier fixed-input misses do not establish that a person cannot get through. The camera obstructions likewise need separate observations at the player's actual eye height.
