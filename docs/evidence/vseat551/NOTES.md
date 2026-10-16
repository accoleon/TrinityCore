# item 551 - vendor passengers appear seated (slice vseat551c; vseat551 is an empty twin without a client)

## Change
- `Unit.h/.cpp`: `_hiddenUntilSeated` + `IsNeverVisibleFor` override (hides from every client, GMs included),
  `SetHiddenUntilSeated`, `thread_local Unit::s_hideNextSummon`.
- `Object.cpp Map::SummonCreature`: consumes `s_hideNextSummon` right after `new` and before `Create`/AddToMap, so no
  create block can ever go out before the seat.
- `Vehicle.cpp InstallAccessory`: `s_hideNextSummon = _me->IsPlayer()` around the SummonCreature (creature vehicles untouched);
  the 550 failed-board guard clears the flag before DespawnOrUnsummon.
- `Vehicle.cpp VehicleJoinEvent::Execute`: for a hidden passenger no TransportEnter spline; `Target->RelocatePassengers()` snaps the
  world position to the seat (transport.pos/seat/guid/vehicleId and the ROOT control were already set above), then it is revealed.
  `Abort` already despawns (hidden units unsummon fine).
- `BaseEntity.cpp`: debug line `VSEAT551 create block of accessory ...` (logger entities.vehicle) per create of an accessory unit.

## Evidence (Andra, human paladin, Outland; bots 2)
- `VSEAT551 ... seated on seat 2 without a board spline, revealing` then
  `VSEAT551 create block of accessory Creature-0-1-530-0-32639-... for Player-1-00000004: transportGuid=Player-1-00000004 seat=2 hidden=false`
  (first and only create of the accessory carries transport guid + seat; no monster move spline is launched for it).
  Same for 32638 (mammoth), 62821/62822 (yak), 231085 seat 1 / 231086 seat 0 (brutosaur).
- Client view (`.wth eval` nameplates): mounted -> 2 plates; relogin mounted (kick, launch, enter-world) -> 2 plates, IsMounted true;
  `.unaura 61425` -> 0 plates, IsMounted false.
- Creature-vehicle accessories (e.g. 29625 -> 29694) still go through the unchanged spline branch (hidden=false).

## Not done / for the human
- Interaction windows (vendor/auction/repair) not opened by an agent: npcflags are untouched, but the wayland check should click them.
- `.npc near` does not list summons; no DB table holds them, so "no leftovers" is the client nameplate count + 550 despawn logs.
- Bot mount path (IsBotSession) was not re-tested: a bot login teleport uninstalls the vehicle before the join runs (both branches cancel cleanly).
- Slice conf has Logger.entities.vehicle=2 (slice only).
