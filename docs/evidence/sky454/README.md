# item 454 - skyriding impulse relay to observers (SMSG_MOVE_UPDATE_ADD_IMPULSE), slice sky454

Branch `slice/sky454` from `bots` 43b066d363. Skyrider: slice `sky454`, account test@test, Chana (guid 1,
level 90, Stormwind -8831.31 555.59 95.42, spells 34090/368896/372610, skill 762 300). Observer: Andra
(guid 4, level 90, moved to the new bnet account obs@obs = game account 38 "4#1"), parked at
-8841.31 555.59 95.42, driven by the client container of slice `sky454obs` (see NOTES.md for the
cross-slice recipe). Slice config: `Skyriding.Enable = 1`, `Logger.spells.skyriding=2,Server`,
`Appender.Opcode=2,1,0,/logs/Opcode.log,w`, `Logger.network.opcode=1,Opcode`.

## Code
- `MovementInfo.h`: `MovementForceType::Impulse = 3` (the type the client echoes in the impulse ack).
- `MovementPackets.h/.cpp`: `MoveUpdateAddImpulse` gains `MovementForce const* Impulse`; `Write()` emits
  `*Status` then `*Impulse` when set (the `MoveUpdateApplyMovementForce` shape).
- `MovementHandler.cpp` HandleMoveAddImpulseAck: relays Status + the acked impulse; comment states the result.

## Per-arm results (both arms: `surge.test` = mount, Skyward Ascent, Surge Forward x3, run by the skyrider)
| | arm 1 Status only (binary 43b066d36381+, build 18:30) | arm 2 Status + MovementForce (rebuilt 18:59) |
|---|---|---|
| impulse acks (Server.log `skyriding impulse-ack`) | 4 (seq 21-24) | 4 (seq 31-34) |
| Opcode.log `SMSG_MOVE_UPDATE_ADD_IMPULSE` to Andra | 2 | 2 |
| observer disconnect | no (Andra online=1 after) | no (Andra online=1 after, 6 sockets on :8185 relay) |
| observer client error lines in world (General/Aurora/Connection) | 0 | 0 |
| Server.log `Unprocessed tail` / `Segmentation|ASSERT|Crash` | 0 / 0 | 0 / 0 |
| smooth/jump verdict | not judgeable: clip `arm1-observer.mp4` (camera pointed at the ground, keybinding dialog up) | not judgeable: clip `arm2-observer.mp4` (camera at the ground; one frame shows the skyrider passing) |

Only 2 of 4 relays reach the observer: the later acks happen > ~200 yd east (Chana at -8620/-8425), out
of the observer's visibility range.

## Chosen layout
Arm 2 (Status + MovementForce) is kept: the observer client accepted it with no disconnect or error, as
it accepted arm 1, so the measurement is "the 12.1.0.69933 client accepts both". Arm 2 is kept because it
carries exactly what the 12.x ack carries (the CMSG ack is MovementAck + MovementForce, measured in
sky448e) and matches the sibling SMSG_MOVE_UPDATE_APPLY_MOVEMENT_FORCE. The visual smoothness
difference is NOT verified.

## Acceptance commands (verbatim output)
```
$ tools/observe/observe sky454 logs --grep 'Segmentation|ASSERT|Crash' --match count
0	Segmentation
0	ASSERT
0	Crash
$ tools/observe/observe sky454 logs --grep 'Unprocessed tail' --match count
0	Unprocessed tail
$ grep "SMSG_MOVE_UPDATE_ADD_IMPULSE" logs/worldserver/Opcode.log      (arm 2 boot; arm 1 boot identical)
S->C: [Player: Andra Player-1-00000004, Account: 38] [SMSG_MOVE_UPDATE_ADD_IMPULSE 0x5E0065 (6160485)]
S->C: [Player: Andra Player-1-00000004, Account: 38] [SMSG_MOVE_UPDATE_ADD_IMPULSE 0x5E0065 (6160485)]
arm 2 Server.log:
skyriding impulse-ack Chana: seq 31 dir 0.2425 0.0000 0.9701 magnitude 50.5080 type 3 origin 0.00 0.00 0.00 id 0000000000000000 transport 0 forceId 0 duration 0 end 0 flags 0
skyriding impulse-ack Chana: seq 32 dir 1.0000 0.0000 0.0000 magnitude 30.0000 type 3 ...
```
Raw clips/shots: `RAW-WINDOWS.md`.
