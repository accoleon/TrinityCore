# item 550 - vendor passenger mounts seated by Vehicle::InstallAccessory (slice vmount550)

Human-driven slice: the human plays a `display wayland` client; acceptance is the human's word, never
an agent screenshot. This file is the hand-off for each relay round.

## Final result (accepted by the human, round 4)

Acceptance, the human's words verbatim (relayed by the main session, 2026-10-15):

> "alliance mammoth: mounting up fine, vendors mounted, logged out mounted, login mounted, vendors still mounted
> correctly, dismounted after correctly despawns the vendors.
> yak: same as alliance mammoth, all correct.
> brutosaur: same as alliance mammoth, all correct.
> logged out while mounted as amelia, logged in as Reyna, no leftover vendors from mounts that I can see. re-logged
> in as Amelia, remain mounted with correctly-mounted vendors."

The Horde mammoth (32640) was not tested, by the human's choice. It uses the same code path and the same SQL as the Alliance mammoth.

### Root cause
When a player is the vehicle base (a vehicle mount), `Unit::Mount` creates the vehicle kit, and
`Unit::CreateVehicleKit` sends SMSG_MOVE_SET_VEHICLE_REC_ID. The client only applies that change when it
sends CMSG_MOVE_SET_VEHICLE_REC_ID_ACK. `Unit::Mount` then called `InstallAllAccessories` in the same call,
so every passenger was seated (VehicleJoinEvent::Execute) 9-90 ms before the client knew the player was a
vehicle. The client then left the passengers unattached where they were summoned. The old SmartAI board
workaround only worked because it boarded about 1 s later, after the ack.

### Core change (commit a): what each hunk does
- `Unit.cpp` `Unit::Mount`: no longer installs the accessories directly. It flags the kit
  (`Vehicle::SetAccessoriesAwaitClientAck(true)`).
- `VehicleHandler.cpp` `WorldSession::HandleMoveSetVehicleRecAck`: when the flag is set and the acked
  VehicleRecID equals the kit's id, it clears the flag and calls `InstallAllAccessories(false)`. Clearing the
  flag means a replayed ack cannot reinstall.
- `Vehicle.h`: the flag `_accessoriesAwaitClientAck` with its setter and getter.
- `Player.cpp` `Player::SendInitialPacketsAfterAddToMap`: covers a mount restored at login. The aura load runs
  `Unit::Mount` before the player is in a map, and the REC_ID sent then is never acked. If the kit still waits,
  this sends SET_VEHICLE_REC_ID again, and the ack installs the accessories through the same path as a normal
  summon. (Installing directly here was tried in round 3 and failed: the board never started and the
  passengers were left unbound.)
- `Vehicle.cpp` `Vehicle::InstallAccessory`: if the installer's board left the accessory neither seated nor
  with a pending join, the accessory is unsummoned. `VehicleJoinEvent::Abort` only covers boards that reached
  `AddVehiclePassenger`. An unbound accessory with summontype 6 (TEMPSUMMON_CORPSE_TIMED_DESPAWN) never
  despawns while alive; that was the round-3 leak. **Limited to player vehicle bases** (`_me->IsPlayer() &&`),
  after review: in the live world DB five creature vehicles have a spellclick spell with no CONTROL_VEHICLE
  aura, so their installer board always fails and the accessory is meant to stay unseated - 29708 Captive
  Proto-Drake (55028; accessory 29805, beam bunny, minion 0), gryphon mounts 47241 / 47316 / 50426
  (88083 / 88258 / 93523; riders 47229 / 47313 / 50427), 58662 Instructor Chillheart's Phylactery Vehicle
  (58662; accessory 58664, minion 0, Scholomance encounter) - 23 spawns that an unconditional guard would have
  deleted on summon. The narrowing cannot change the accepted result: no board failed in the round-4 runs.
- `Unit.cpp` `Unit::_ExitVehicle`: an accessory leaving because its vehicle base is being removed from the
  world unsummons at once (`UnSummon(0)`) instead of after 2 s. The base's grid can stop updating before a
  delayed unsummon fires, which left the previous session's passengers standing until the next login.

**Fork-only, leave out of an upstream PR:** the `IsBotSession()` branches. One is in `Unit::Mount`
(`if (player->GetSession()->IsBotSession() && IsInWorld()) InstallAllAccessories(false); else ...`); the
other is the `IsBotSession()` branch in `Player::SendInitialPacketsAfterAddToMap`. They exist because the
fork's server-side bots never ack. Upstream, `Unit::Mount` would call
`GetVehicleKit()->SetAccessoriesAwaitClientAck(true);` unconditionally, and the Player hook would only call
`SendSetVehicleRecId(...)`.

### SQL (commit b): `sql/updates/world/master/2026_10_15_01_world_vendor_mount_ride_spellclick.sql`
Every statement is idempotent; it runs on a DB with or without the live workaround.
- spellclick: 32633/32640 -> 61424, 62809 -> 122729, 305 -> 46598 (hardcoded ride spell; 465235 is the
  Brutosaur's MOUNTED aura and the client data has no ride spell of its own);
- deletes the board rows: smart_scripts id 10 on 32638/32639/32641/32642/62821/62822, id 0 on 231085/231086;
- AIName decision: 231085/231086 go back to '' (they ran SmartAI only for the deleted board row and have no
  other rows). 62821/62822 KEEP SmartAI: they still carry smart_scripts id 10000 (event 0 -> cast 211064, from
  a spawn pack).
- Kept from the workaround: 305 VehicleId 8702, its vehicle_template_accessory rows (minion = 1), the
  passengers' npcflag, vehicle_seat_addon 24814/24815.
Note: the file's hash changed after it had been applied in this slice (the AIName statement was added), so
the updater re-applied it: `Reapplying update ... '28BBC06' -> 'A074084' (it changed)`. It never left the
slice.

### For the orchestrator: overlap with root `local_sql_fixes` (owned by the orchestrator, not edited here)
- `local_sql_fixes/world/2026_09_26_03_world_brutosaur_vehicle.sql`:
  - section 3: `UPDATE creature_template SET ainame = 'SmartAI' WHERE entry IN (231085, 231086)` - superseded
    (reverted to '');
  - section 5: `INSERT INTO npc_spellclick_spells (305, 465235, 1, 0)` - superseded (spell_id -> 46598; the
    row itself must stay, the accessory loader requires it);
  - section 6: the smart_scripts DELETE + INSERT for 231085/231086 id 0 - superseded (deleted).
  - Sections 1, 2, 3 (npcflag) and 4 stay as they are and are still needed.
- `local_sql_fixes/world/2026_09_26_05_world_mount_passenger_ai_seating.sql`: wholly superseded. Section 1
  (spellclick -> 61425/61447/84101) is overridden; section 2 (the id 10 smart_scripts rows and
  `ainame = 'SmartAI'` on 62821/62822) is deleted. The AIName on 62821/62822 is deliberately left, because
  of the id 10000 rows.
- Also outdated: the comment in `Unit::HandleSpellClick` (fork patch 0083) that demoted the "not a valid vehicle
  enter aura" log to debug cites this workaround. With ride-aura rows that branch no longer runs for these
  mounts; it is harmless and left untouched.

### Not fixed (cosmetic, out of scope)
- The passengers jump from the player's centre onto their seats. This is the client's seat-enter animation from
  VehicleSeat DB2 (EnterAnimStart 37 / EnterAnimLoop 38, arc 1.5-4.0, 0.6-1.0 s). The seat offsets are relative
  to model bones, so the server cannot summon a passenger at its seat's world position. The human accepted
  round 4 as is.
- The Brutosaur auctioneer (231085) shows a generic vendor cursor. Its IconName is NULL, as on 51 of 79
  auctioneer templates, so there is no data convention to copy.
- A cross-map teleport removes the vehicle kit (`Unit::RemoveFromWorld` -> `RemoveVehicleKit(true)`). This is
  untested upstream behaviour.

### Source map (this tree, after the change)
`Unit.cpp` Unit::Mount ~8315, CreateVehicleKit ~12305, Unit::HandleSpellClick ~12902, _ExitVehicle ~13106,
SendSetVehicleRecId ~14260; `Vehicle.cpp` InstallAllAccessories 97, InstallAccessory 396, VehicleJoinEvent::Execute
~820, ::Abort ~955; `VehicleHandler.cpp` HandleMoveSetVehicleRecAck 199; `Player.cpp`
SendInitialPacketsAfterAddToMap ~26120.

The rounds below cite `VMOUNT550 t=<getMSTime>` debug lines. That logging was removed in the final commit;
it existed only in the slice's intermediate commits.

## Round 1 - baseline (intermediate commit, since squashed)

State staged in the slice (no core fix yet):
- `sql/updates/world/master/2026_10_15_01_world_vendor_mount_ride_spellclick.sql` (applied, `updates`
  row RELEASED 2026-10-15 18:24:45): spellclick 32633/32640 -> 61424, 62809 -> 122729, 305 -> 46598;
  passenger AI board rows deleted (id 10 on 32638/32639/32641/32642/62821/62822, id 0 on 231085/231086).
- Debug logging, prefix `VMOUNT550 t=<getMSTime>` on logger `entities.vehicle` (enabled at level 2 in the
  slice's `configs/worldserver.conf`):
  - `Vehicle::InstallAccessory` - after `SummonCreature` and after the installer's `HandleSpellClick`;
  - `VehicleJoinEvent::Execute` / `::Abort`;
  - `Unit::SendSetVehicleRecId` (SMSG_MOVE_SET_VEHICLE_REC_ID + SMSG_SET_VEHICLE_REC_ID) and
    `WorldSession::HandleMoveSetVehicleRecAck` (the client's CMSG_MOVE_SET_VEHICLE_REC_ID_ACK);
  - `BaseEntity::BuildCreateUpdateBlockForPlayer` for any unit with UNIT_MASK_ACCESSORY (onVehicle,
    transport guid, seat).
  Grep: `tools/observe/observe vmount550 logs --grep VMOUNT550 --lines 200`.

Source map (this tree): `Vehicle.cpp` InstallAccessory ~396, Execute ~820, Abort ~960;
`Unit.cpp` Mount 8315 (CreateVehicleKit -> SendOnCancelExpectedVehicleRideAura -> InstallAllAccessories,
all in the same call), CreateVehicleKit 12299, SendSetVehicleRecId ~14255; `VehicleHandler.cpp:199` ack.

Hypotheses to test with the log:
1. (new, strongest) For a PLAYER vehicle base the vehicle kit is announced with SMSG_MOVE_SET_VEHICLE_REC_ID,
   a move-ack'd change: the client applies the vehicle id only when it sends the ACK. `Unit::Mount`
   installs the accessories in the same call, so the passengers are boarded (join Execute one update
   later) before the client has acked -> the client gets "enter seat N of a unit that is not (yet) a
   vehicle" and leaves them on the ground. The AI board ran >= 1 s later, after the ack. The log order
   `send SET_VEHICLE_REC_ID` -> `join Execute` -> `recv ..._ACK` would confirm it.
2. Create block before vs after the board (create block with onVehicle=0 then a transport-enter spline).

Mount spells (client data, wowdb2): 61425 (mammoth A, misc1 32633), 61447 (mammoth H, misc1 32640),
122708 (Grand Expedition Yak, misc1 62809), 465235 (Trader's Gilded Brutosaur, misc1 305).

## Round 1 - human result (verbatim, relayed by the main session; Horde mammoth not tested)

"Alliance mammoth: passengers spawned midair, dropped to ground. when i move the mammoth, they remain where
they were spawned, on the ground. both vendors are interactable and open their vendor/repair windows. when i
dismount, the two vendors get "relocated" to where i am, (side by side next to my character) and despawns after
their flavor chat message.
Yak: passengers spawned midair, dropped to ground. moving the yak, they remained where they dropped on the
ground. both vendors interactable. when i dismount, they both relocate to where i am, _midair_, then despawn
while in the air.
Brutosaur: spawn just above ground floating, moving mammoth they remain where they spawned - floating, their
feet are not touching the ground and they're not doing a falling animation, both are interatable though the
auctioneer doesn't show the auctioneer icon (instead showing a generic vendor cursor when hovering my mouse over
it. dismounting makes them despawn."

## What the round-1 log proves (VMOUNT550 lines, getMSTime ms)

Every summon (3x mammoth A, 3x yak, 4x Brutosaur) has the same order, e.g. the first mammoth:
```
t=292420 send SET_VEHICLE_REC_ID 312 for Player-1-00000002
t=292420 summoned accessory Creature-...-32638-...7DB for vehicle base Player-1-00000002 (vehicleId 312) seat 1
t=292420 installer board of ...7DB seat 1: pendingJoin=true onVehicle=false
t=292420 summoned accessory ...32639-...7DC ... seat 2
t=292421 installer board of ...7DC seat 2: pendingJoin=true onVehicle=false
t=292421 join Execute: passenger ...7DC -> base Player-1-00000002 seat 2
t=292421 join Execute: passenger ...7DB -> base Player-1-00000002 seat 1
t=292481 recv MOVE_SET_VEHICLE_REC_ID_ACK 312 for Player-1-00000002
```
- The installer's board never fails and is never aborted: no `join Abort` line in the whole run. Server-side
  the passengers ARE seated (join Execute), 1 ms after the summon.
- Both seats complete **before** the client acks the vehicle id: ACK - Execute = 60 / 79 / 90 / 79 / 70 / 69 /
  69 / 9 / 80 / 70 / 9 / 70 ms over the 12 summons. Never once after.
- No `create block` line at all: the creature's create block is built inside `SummonCreature` (map add ->
  visibility on create), i.e. before `InstallAccessory` sets UNIT_MASK_ACCESSORY, so the client gets a plain
  standing creature first and the board (transport-enter spline on the player's guid) next - for both the
  installer and the old AI path. What differs between the two paths is only the ACK: the AI board ran ~1 s later.
- Fits the human's picture: the client takes the seat offsets but does not attach to a player it does not yet
  know as a vehicle ("spawned midair, dropped"); on dismount the server exit relocates them next to the player.

## Round 2 - core change (this commit)

`Unit::Mount` (Unit.cpp ~8330) no longer calls `InstallAllAccessories` right after `CreateVehicleKit` for a
player; it flags the kit (`Vehicle::SetAccessoriesAwaitClientAck`, Vehicle.h) and
`WorldSession::HandleMoveSetVehicleRecAck` (VehicleHandler.cpp) installs them when the ack's VehicleRecID matches
the kit's id (flag cleared, so a replayed ack does not reinstall). Fork-only line: a bot session (no client,
never acks) installs immediately. The `VMOUNT550` debug lines stay until acceptance and must be removed before
the final commit.

Separate cosmetic issue (not fixed): Killia (231085, auctioneer) shows a generic vendor cursor. Her
`creature_template.IconName` is NULL, like 51 of the 79 auctioneer templates (28 are ''), so there is no
data convention to copy; not a confident one-line fix.

## Round 2 - human result (verbatim)

"alliance mammoth: vendors seem to spawn from me/center of mount, then "jump" onto the mount. dismount despawns
them correctly. logging out while mounted, the vendors despawn while i remain mounted, so my mount has no vendors.
yak: same behavior as alliance mammoth
brutosaur: same behavior as alliance mammoth.
horde mammoth: did not bother to test."
(Horde mammoth out of scope by the human's choice - same code path.)

## What the round-2 log proves

- Mounting live: `send SET_VEHICLE_REC_ID` -> `recv ..._ACK` 40-50 ms later -> summon + installer board +
  join Execute all in the ACK's tick (e.g. t=390625 send 312, t=390675 ACK, t=390675 summon x2, Execute x2).
- Re-login while mounted (Brutosaur, then yak):
  ```
  t=359724 send SET_VEHICLE_REC_ID 8702 for Player-1-00000002
  t=359730 create block Creature-...-231085-...0800 for Amelia: onVehicle=false transport=0 seat -1
  t=359730 create block Creature-...-231086-...07FF for Amelia: onVehicle=false transport=0 seat -1
  ```
  No ACK ever follows the REC_ID sent from `Unit::Mount` during the aura load (the player is not in a map yet),
  so the deferred install never ran. The two create blocks are the PREVIOUS session's passengers (summoned at
  t=346411): on logout `Unit::_ExitVehicle` schedules `UnSummon(2000)`, but the grid goes idle with the player
  gone, so they wait, unseated, until the player returns and then vanish - the "vendors despawn" the human saw.

## Round 3 - change (this commit)

- `Player::SendInitialPacketsAfterAddToMap`: a vehicle kit still awaiting the ack installs its accessories
  there (the client knows the vehicle id from its own create object; nothing will ack the pre-login REC_ID).
  Same single installer board - no second board.
- `Unit::Mount`: the bot-session immediate install now also requires `IsInWorld()` (otherwise the login hook does it).
- `Unit::_ExitVehicle`: an accessory leaving because its vehicle base is being removed from the world unsummons
  at once (`UnSummon(0)` when `IsDuringRemoveFromWorld()`), instead of 2 s later on a grid that stops updating.

The "spawn at the player's centre, then jump" is the client's seat-enter animation, defined by client data, not
by the server: VehicleSeat 2764 / 11333 / 24814 (mammoth / yak / Brutosaur seat 1) all carry EnterAnimStart 37,
EnterAnimLoop 38 (jump start / jump), EnterMinArcHeight 1.5 - EnterMaxArcHeight 4.0, EnterMinDuration 0.6 -
EnterMaxDuration 1.0 s, EnterSpeed 10. Their AttachmentOffsets (0,0,0 / -0.2,0,-0.2 / 0.1,0.2,0.2) are relative to a
model bone (AttachmentID 14/15/13), so the server cannot compute the seat's world position to summon there without
the M2 bone data. Avoiding the arc would mean creating the accessory already seated (create object carrying the
passenger state), a bigger change than this item. Left alone pending the human's call.

## Round 3 - human result (verbatim) - REGRESSION

"alliance mammoth: on logging back in, the vendors appear on the ground. when i dismount, they do not despawn, and
remain on the ground, even after i log out and log back in.
yak: same behavior. now I have 4 vendors on the ground even when i'm not mounted (2 from mammoth, 2 from yak)
brutosaur: same behavior. now i have 6 vendors around my area.
the not-despawned vendors are persistent in the game world. i logged out of Amelia (who summoned them) and logged
onto Reyna, and I can see and interact with the vendors, who are still standing on the ground, and they are fully
interactable. for all the mounts, when i mount up again, they come with new vendors and they mount correctly and
despawn when i dismount. the ones that spawned when i log in (after i log out while mounted) remain spawned."

## What the round-3 log proves

The login install from `SendInitialPacketsAfterAddToMap` ran, but its board never started - no
`scheduling enter vehicle` line (Vehicle::AddVehiclePassenger), no join event, no join Execute:
```
t=192528 send SET_VEHICLE_REC_ID 312 for Player-1-00000002          (Unit::Mount during the login aura load)
t=192536 summoned accessory ...32638-...7E1 for vehicle base Player-1-00000002 (vehicleId 312) seat 1
t=192536 installer board of ...7E1 seat 1: pendingJoin=false onVehicle=false
t=192536 summoned accessory ...32639-...7E2 ... seat 2
t=192536 installer board of ...7E2 seat 2: pendingJoin=false onVehicle=false
```
(the yak login at t=106409 has the same `pendingJoin=false onVehicle=false`). Every live summon instead shows
`scheduling enter vehicle` + `pendingJoin=true` + join Execute. So the ride spell's board fails during login (the
cast result was not logged - added now). An accessory that never boarded is bound to nothing: the kit's
Uninstall/RemoveAllPassengers only reaches seated or pending passengers, and summontype 6
(TEMPSUMMON_CORPSE_TIMED_DESPAWN) never expires while alive - hence the persistent vendors. The round-3
`UnSummon(0)` is not involved: it is in `_ExitVehicle`, which a passenger that never boarded never reaches.
The orphans were temp summons (no `creature` rows; the only rows for those entries are TDB spawns on map 2222),
so the round-4 worldserver restart removed all 6.

## Round 4 - change (this commit)

- `Player::SendInitialPacketsAfterAddToMap`: no longer installs. When the kit still awaits the ack it RE-SENDS
  SET_VEHICLE_REC_ID (now that the client is in the world), so the install goes through the same ack path that
  works for a live summon (bot session: installs directly, it never acks).
- `Vehicle::InstallAccessory`: if after the installer's HandleSpellClick the accessory is neither seated nor has
  a pending join, unsummon it (upstream's comment assumed VehicleJoinEvent::Abort covers every failure; it only
  covers boards that reached AddVehiclePassenger). Removes this whole leak class.
- `Unit::HandleSpellClick`: VMOUNT550 debug line with the ride spell's cast result.
