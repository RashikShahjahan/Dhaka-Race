# Dhaka Life audio plan

Start with one walk from the Banasree apartment to Shital Tea House, then drive home in the rain. The player should hear the street open up at the door, pick out a rickshaw passing, follow the seller's voice and hear the cup meet the saucer. Footsteps should tell them what they're walking on without setting the beat for the whole scene.

## What stands out today

These observations come from listening to the existing 41-second [native preview](../Unreal/Tests/Soundscape.cpp) and inspecting the playback code. The preview isolates the city. The final balance with music, encounters, thunder and interface sounds still needs a listening pass in Unreal.

| Preview time | What to listen for | Likely cause |
| --- | --- | --- |
| 0–10 s, Sadarghat | A regular low thump dominates the walk. The waterfront is hard to place. | Three synthesized takes per surface share the same two impacts. Player footsteps have a fixed base gain. |
| 10–15 s, crossing | The bell cuts through clearly. The engine sounds like a rising tone. | Most motor vehicles share one short loop. Buses and other heavy traffic share another. |
| 15–23 s, stall | The same tea exchange heard at the waterfront plays again. | The street order resets on a large move. The crowd also reuses foreground lines. The preview jumps locations, so test repetition on a continuous walk too. |
| 23–41 s, storm, shop and home | Rain and frying both produce a sustained hiss. The room changes are easier to hear from speech and footsteps. | Both sounds use filtered noise and short ringing tones. The fan and stove also recur across rooms. |

## 1. Make a fair comparison

Keep the original preview before running `./Unreal/test-native.sh --audio`, which overwrites `Unreal/Saved/DhakaSoundscape.wav`. Record the packaged Road 5 replay with sound enabled in daylight and rain. From `Unreal/`, run `./PlayPackaged.command -DhakaG1=day -DhakaProfile=M4` and repeat with `-DhakaG1=rain`. Include a separate normal-play recording of a neighbour encounter, a replayed line, a purchase and a storm. Confirm which channels are audible in each recording.

Compare the same actions at matched playback loudness on headphones and Mac speakers. Keep the original levels for peak checks. If the packaged build has dropouts, crackling or cut-off lines, isolate those first by comparing the city alone with the full output.

## 2. Fix the most frequent sounds first

Use [Soundscape.cpp](../Unreal/Source/DhakaLife/Soundscape.cpp) for timing and level changes and [soundscape.py](../Unreal/soundscape.py) for source material. Keep the existing stereo positioning, wall filtering, foot contacts and counter handoff timing.

1. Try player footsteps 5 dB lower. Soften the low impact, vary weight with movement speed and prevent consecutive identical takes. Compare the same walk with only the gain changed, then with new takes. Keep the difference between tile, paving, soil and asphalt audible. Let wetness blend in a splash without doubling the impact.
2. Keep the recorded Bangla voices at natural pitch. Remember recently heard lines across nearby doors and travel. Give each foreground exchange a cooldown, starting at 60 seconds. Allow a quiet gap if all suitable lines are on cooldown. Keep deliberate phone replays immediate.
3. Separate the purchase chime from eating and drinking sounds. They currently share a playback channel that stops the previous cue. Try the chime 5 dB lower and suppress duplicate notifications for one action.

**First review** — Compare the original and revised walk, crossing and purchase before expanding the sound library. Listen for the cup, the passing bell and a complete spoken line while walking. Reject changes that make the city feel empty.

## 3. Give places and vehicles distinct sounds

Pilot a small set of original or licensed recordings. Start with shoes on paving and tile, rain on a tin awning, wet tyres, pan sizzle and a CNG passing a bus. Track sources, edits and redistribution terms alongside the assets. Keep the [Bangla credits](../Unreal/Data/Bangla/CREDITS.txt) with the existing recordings.

- **Street and river.** Use different idle and moving layers for a CNG and a bus. Drive engine load and braking from elapsed time or the simulation's smoothed acceleration. The current brake threshold uses speed change per frame, so the same stop can sound different at 30 and 60 fps. Keep the rickshaw bell tied to the passing cycle. At Sadarghat, leave space for water, launches and ferry calls.
- **Shop and apartment.** Localize frying at the stove and individual drops at the roof. Fade the street through the entrance. Keep the apartment quieter, with occasional household sounds and the existing power-cut behaviour. Use a separate indistinct crowd recording so the seller's line is heard once.
- **Asset budget.** Keep moving sources mono for positioning. Check the baked bank size, loaded memory and source count before expanding. The current mixer loads the whole bank and publishes up to 32 sources.

**Second review** — Without looking, distinguish the river, rainy pavement, tea counter and apartment. Stay at the counter for two minutes and listen for obvious loops, repeating dialogue and abrupt changes when turning or crossing the door.

## 4. Balance the complete game

[prepare.py](../Unreal/prepare.py) folds the 71-second stereo music track to mono. [DhakaMode.cpp](../Unreal/Source/DhakaLife/DhakaMode.cpp) also assumes mono when queuing and timing it. Preserve stereo through both steps and check two complete loop boundaries. Try quiet stretches between plays if the track draws attention through repetition.

Set the mix around intelligible neighbour dialogue. Lower music and competing chatter smoothly while a line plays, then restore them as it ends. The current encounter panel lowers the entire city to 20% even between lines. Check that softer cues remain audible and that thunder does not cover speech. Add saved volume controls for music, dialogue, city and effects while preserving existing mute choices.

## Release checks

- Extend [the native tests](../Unreal/Tests/Soundscape.cpp) to check repeat suppression, contact timing, equivalent braking at 30 and 60 fps, transitions and the 32-source limit. Retain the existing panning, obstruction, mute, weather and blackout checks.
- Check the combined Unreal output for clipped peaks, interrupted cues and gaps during the music loop. Compare Road 5 frame times with audio enabled before and after the changes.
- Listen at a single comfortable volume through a walk, purchase, conversation and drive. The player should be able to follow every neighbour line without adjusting the volume, hear a vehicle approach from the correct side and recognize the change from rain outside to shelter indoors.
