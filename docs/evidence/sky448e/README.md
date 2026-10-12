# item 448 slice E - CMSG_MOVE_ADD_IMPULSE_ACK reader (sky448e)

Branch `slice/sky448e` from `slice/sky448d` (a32bf97840). Fix commit a6131b45b4. Setup as sky448d
(`docs/evidence/sky448d/README.md`): Chana guid 1, level 90, Stormwind -8831.31 555.59 95.42, spells
34090/368896/372610, skill 762 300; slice-only config `Skyriding.Enable = 1`,
`Logger.spells.skyriding=2,Server`, `Appender.Opcode=2,1,0,/logs/Opcode.log,w` +
`Logger.network.opcode=1,Opcode` (the tail warning is a `network.opcode` TRACE line).

## Problem
Every ack logged `Unprocessed tail data (read stop at 71 from 122) Opcode [CMSG_MOVE_ADD_IMPULSE_ACK ...]`:
`MoveAddImpulseAck::Read()` read only the MovementAck (MovementInfo + AckIndex).

## Layout, from hex dumps (temporary probe build, then removed)
The probe dumped `_worldPacket` in full (bytes 0-3 = the 4-byte opcode `6E 00 41 00` = 0x41006E) and the
SMSG we sent. Two impulses:

```
SMSG_MOVE_ADD_IMPULSE seq 21 dir 12.2500 0.0000 49.0000 hex 01A001040815000000000044410000000000004442
CMSG_MOVE_ADD_IMPULSE_ACK size 122 hex 6E00410001A001040800008000406200008C42250E3DFD09C6C3E50A44FA3CC04200000000000000000000000000000000000000000000803F01000000004192D8C040150000000000000000000000000000000000425B783E00000000425B783F000000003D084A4200000000000000000000000000000000C0
ack rpos 71 ackIndex 21 time 237322892 pos -8831.310 555.590 96.119 flags 0x624000800000 adv true

SMSG_MOVE_ADD_IMPULSE seq 22 dir 30.0000 0.0000 0.0000 hex 01A0010408160000000000F0410000000000000000
CMSG_MOVE_ADD_IMPULSE_ACK size 122 hex 6E00410001A001040800008000406200007A50250E8B0209C6C3E50A44E36D2E4300000000000000000000000000000000000000000000803F01007F6A6E41300620BF1600000000000000000000000000000000000000803F0000000000000000000000000000F04100000000000000000000000000000000C0
ack rpos 71 ackIndex 22 time 237326458 pos -8768.636 555.590 174.429 flags 0x624000800000 adv true
```

The status read is correct: the guid (`01 A0 01 04 08`) matches the SMSG's mover, AckIndex = the SMSG's
sequence (21, 22), the position is the player's, and the adv-flying block is read (`adv true`).

The 51-byte tail (packet offset 71..121) is exactly a `MovementForce` in the
`MoveApplyMovementForceAck` layout (our existing `operator>>(ByteBuffer&, MovementForce&)`):

| tail off | type | ack 21 (ascent) | ack 22 (Surge Forward) | meaning |
|---|---|---|---|---|
| 0-1 | packed guid | `00 00` | `00 00` | ID (empty) |
| 2-13 | 3x float | 0 0 0 | 0 0 0 | Origin |
| 14-25 | 3x float | 0.2425 0 0.9701 | 1.0 0 0 | Direction = sent vector, normalized (12.25/50.508, 49/50.508) |
| 26-29 | uint32 | 0 | 0 | TransportID |
| 30-33 | float | 50.5080 | 30.0000 | Magnitude = length of the sent vector (sqrt(12.25^2+49^2) = 50.508) |
| 34-37 | int32 | 0 | 0 | MovementForceID |
| 38-41 | int32 | 0 | 0 | DurationMs |
| 42-45 | uint32 | 0 | 0 | EndTimestamp |
| 46-49 | uint32 | 0 | 0 | Flags |
| 50 | 2 bits + pad | `C0` | `C0` | Type = 3 (not named by `MovementForceType`, which has 0/1) |

## Fix (a6131b45b4)
- `MovementPackets.h/.cpp`: `MoveAddImpulseAck` gains `MovementForce Impulse`; `Read()` = `>> Ack; >> Impulse;`.
- `MovementHandler.cpp` HandleMoveAddImpulseAck: logs the decoded impulse at DEBUG (`spells.skyriding`,
  `skyriding impulse-ack ...`). The hex probe is removed.
- **Relay unchanged**: SMSG_MOVE_UPDATE_ADD_IMPULSE still writes the MovementInfo only. Its 12.x layout
  could not be established from bytes - no observer client in the slice and no reference core
  (stefalwow, RoleplayCore, RoleplayCore-12.1-ulatek, Voidspark, LrdPsychoChains) writes more than the
  status. By analogy with SMSG_MOVE_UPDATE_APPLY_MOVEMENT_FORCE (Status + Force) it likely also carries
  the impulse; unverified, so not sent.

## Final check (boot of a6131b45b4, Skyriding.Enable = 1)
- DBErrors.log lines matching `skyrid|404464|404468|372773|406095`: 0; Server.log `Segmentation|ASSERT|Crash`: 0.
- `observe sky448e logs --grep 'Unprocessed tail' --match count` -> `0	Unprocessed tail`;
  Opcode.log: `SMSG_MOVE_ADD_IMPULSE` 3, `CMSG_MOVE_ADD_IMPULSE_ACK` 3, `Unprocessed tail` 0.
- Take-off, Surge Forward, Skyward Ascent:
```
skyriding impulse-ascent Chana: pos -8831.31 555.59 95.42 ... vigor 2/3 advVel 0.00
skyriding impulse-ack Chana: seq 31 dir 0.2425 0.0000 0.9701 magnitude 50.5080 type 3 origin 0.00 0.00 0.00 id 0000000000000000 transport 0 forceId 0 duration 0 end 0 flags 0
skyriding impulse-facing Chana: pos -8769.62 555.59 174.47 ... vigor 2/3 advVel 15.01
skyriding impulse dir 30.00 0.00 0.00
skyriding impulse-ack Chana: seq 32 dir 1.0000 0.0000 0.0000 magnitude 30.0000 type 3 origin 0.00 0.00 0.00 id 0000000000000000 transport 0 forceId 0 duration 0 end 0 flags 0
skyriding sample Chana: pos -8746.36 555.59 174.43 ... advVel 44.15
skyriding impulse-ascent Chana: pos -8581.76 555.59 174.43 ... advVel 38.15
skyriding impulse-ack Chana: seq 33 dir 0.2425 0.0000 0.9701 magnitude 50.5080 type 3 ...
skyriding sample Chana: pos -8553.05 555.59 196.52 ... advVel 63.24
```
  The ascent vector is the constant (12.25, 0, 49) seen in the probe boot (seq 21); Surge Forward sent
  (30, 0, 0). Both acks decode to that vector's unit direction and length.

Raw windows: `RAW-WINDOWS.md`.
