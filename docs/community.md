# Friends, voice and moderation

In an authenticated walking session press **P**, then **Enter**. Type a command and press Enter to send it. Use the up and down arrows to scroll, Tab to recall the last command and Esc to return. Commands use lowercase words. Messages and reasons accept up to 76 printable ASCII characters. For a list of commands enter `social`.

## Meet and stay in touch

1. Type `social near` to find an avatar's current number. Numbers change between visits. The list only includes people visible in the same apartment or on the same street.
2. Type `social add 2` to request contact with player 2. They can open `social friends` and use `social add c8` to accept or `social forget c8` to decline. Use the c-number shown **in your own phone**. It stays valid across logins. Each person has their own address book.
3. After both players add each other, try `social send c8 Meet by the gate` or `social invite c8 Tea at five`. Both reach offline friends. A social invitation is a note with an RSVP. Use the separate home, work or event controls to grant access or schedule an activity.
4. Type `social inbox` for the latest five messages. Use `social accept 4` or `social decline 4` to respond to invitation 4. Use `social sent` to see the result. Queued means saved. Delivered means the server returned that message on an inbox page. It does not prove someone read it. Opening the page again after a lost reply is safe. Follow the prompt for older pages.
5. Type `social mute 2` to stop communication in both directions while keeping the contact. Type `social block 2` to also remove the friendship and requests. Both persist across sessions and cancel queued letters, unanswered invitations, trades and pending games between the pair. Use `social unmute c8` or `social unblock c8` to reverse the corresponding control. Both players must add each other again after a block. Revoke an existing guest key separately at the building.
6. Use `social report 2 reason` or `social report c8 reason` to report a player. Use `social flag 4 reason` to attach the exact message received as mail 4. You can still report after a block. A report does not automatically impose a penalty.

### Nearby voice

Voice starts off on every login. To listen, type `social voice on` and leave the services screen. To transmit, hold **Left Alt** (left Option on Mac). The game opens the capture device only after you opt in and press the key. Release it, switch focus or open the command screen to stop. Use `social voice off` to also stop hearing others. The HUD shows when your mic is live and the session number of a nearby talker. Use that number to mute, block or report them. The dialogue volume slider affects playback.

On Mac, grant microphone access to the game or Unreal Editor when prompted on first use. If access was denied, review the app's Microphone setting in System Settings under Privacy & Security. Quit and reopen the app after changing permissions. The packaged application needs both the microphone usage description from the [project template](../Unreal/Resources/Mac/Info.Template.plist) and the audio-input entitlement in its signature. A headless probe cannot test capture or playback. Inspect the staged build from the Unreal directory with

```sh
app=Saved/StagedBuilds/Mac/DhakaLife.app
plutil -extract NSMicrophoneUsageDescription raw "$app/Contents/Info.plist"
codesign -d --entitlements - "$app"
```

The [relay](../Unreal/Source/DhakaLife/DhakaServer.cpp) uses server positions, requires both parties to opt in and excludes other apartments, the street outside a flat and players in different vehicles. Gain falls to zero at 16 metres. Each [voice frame](../Unreal/Source/DhakaLife/VoiceFrame.h) carries 40 ms of 8 kHz mono audio. The server accepts up to 25 frames per second on average per speaker. Each client mixes at most eight talkers. Voice uses the game connection. The server forwards audio without saving a recording. Mail, reports and appeals are stored in PostgreSQL and included in backups. Keep tests on a trusted network.

## Case review

An operator with database access assigns roles per world. Use separate accounts for moderator duties. From the Unreal directory, with the same database environment as the server, run for example

```sh
python3 community.py --world dhaka role maya reviewer 'Review trial'
python3 community.py --world dhaka role imran moderator 'Evening coverage'
python3 community.py --world dhaka role anika admin 'Escalations and appeals'
python3 community.py --world dhaka role maya none 'End of trial'
```

Role changes take effect on the next staff command. Use `social staff` for role information. The reporter and subject cannot adjudicate their own case. All enforcement commands take a **case number** and a reason. Commands affect the reported character in this world only.

| Role | Controls |
| --- | --- |
| Reviewer | `social cases` lists open cases. `social review 3` opens case 3, its attached evidence and recent history. |
| Moderator | Also `social silence 3 reason`, `social unsilence 3 reason`, `social remove 3 reason` and `social close 3 reason`. A moderator cannot enforce against staff. |
| Admin | Also `social suspend 3 reason` and `social restore 3 reason`. An admin can handle reports against other staff. |

Silence stops player communications. Removal ends the current session and allows a fresh ticket. Suspension stops login and persists through restarts. Use the original case to lift each restriction. Closing a case removes it from the queue and leaves its sanctions in place. Review the case before acting and review it again after an appeal.

Use `social status` to see recent actions affecting you and `social appeal 3 reason` to request review. Suspended players use the world's published support channel. After verifying account ownership, an operator can enter `python3 community.py --world dhaka appeal nadia 'Please review the original message'`. This reopens the suspension case and records the database operator. The command cannot change the sanction. The report, case log, sanctions and role log retain the actors, reasons and timestamps. Only a message explicitly flagged by its recipient is shown to staff through the game.

## Verification

Run `./Unreal/test-native.sh --m10` from the repository root. The [native scenarios](../Unreal/Tests/Community.cpp) and [database fixture](../Unreal/test_m10.py) use a temporary PostgreSQL cluster with no TCP listener. They exercise offline delivery, restart, mutual acceptance, blocked communication, apartment privacy, distance, voice sample conversion, command permissions, a rejected audit write, removal, suspension, appeals and reversal. Repeat `--m4`, `--m6`, `--m8` and `--m9` for authoritative movement, apartment access, transaction replay and payroll.

For an end-to-end microphone check, use separate computers and headphones. With voice off verify silence, then opt in on both and speak in turn. Walk apart until the other voice fades. Repeat across a closed flat door, then give the visitor a key and repeat inside. Block the speaker, reconnect and opt in again. Verify silence and check that new invitations and messages fail. Test focus loss and denial of microphone access. These device and listening checks require human participants.
