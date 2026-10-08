# Item 332 - Archmage Celindra (261304, spawn 11800212) placement settled

Slice `slice-celindra` (branch `slice/slice-celindra`, from `bots` `b4489083653a`), 2026-10-08, headless
client with GM character **Chana** (account 1, Warrior) + bot **Trailbot** for the console resolver.
**Defect confirmed**: the authored `position_z` 71.7624 is not a surface a player can stand on at her
x,y; the fix ships as `sql/updates/world/master/2026_10_08_11_world_silvermoon_celindra_ground.sql`.

## The row

```
guid     id     map zoneId areaId position_x position_y position_z spawntimesecs name             npcflag
11800212 261304 0   15969  16082  8564.36    -4817.12  71.7624    120           Archmage Celindra 17
```
`creature_trainer` (261304, 900002, 42681, 0), `trainer_spell` 2 rows for 900002 (unchanged - the
trainer service was already live; this item is only the spawn).

## Where 71.7624 came from, measured

The 2026-10-03 hub floor probe landed a character from z=100 at **8566.747 -4817.031 71.762436** -
2.4 yd east of the pin - and copied that z into the row. The z is real; it just belongs to a surface
~1-2 yd away, not to her x,y.

### Land-from-above at her own x,y (`.go xyz 8564.36 -4817.12 <z> 0`, then the next command's GM.log line)

| asked z | where the character ended (next command) | note |
|---|---|---|
| 90 | X 8565.134 Y -4817.8906 **Z 71.283195** Area 16079 | drifted 0.87 yd east onto the ledge |
| 95 | X 8566.289 Y -4817.048 **Z 72.302505** Area 16079 | drifted 2.28 yd east onto the ledge |
| 71.7624 | X 8564.36 Y -4817.12 **Z 45.650917** Area 16079 | **falls 26.1 yd** to the terrace |
| 60 | X 8564.36 Y -4817.12 **Z 45.65152** Area 16079 | same terrace, same x,y |

A character teleported to her x,y at any z between 45.65 and 71.76 does not stop above the terrace:
**the only player-collidable floor at 8564.36 -4817.12 is the terrace at ~45.6509.** This reproduces
the earlier slice's reading (45.6458); it is not a teleport artifact.

### Control (same client, same method)

`.go xyz 8553.13 -4811.50 45.546204 0` (Narinth's own row z) -> the character stands exactly at
**8553.13 -4811.50 45.546204**, and `/target Magistrix Narinth` + the interact key opens her gossip
(`GossipFrame:IsShown()` = 1, pinned at 15,109 317x465; print `GOSSIP -99 SHOWN 1 VIS true`).

### The server's static-height resolver is not the walkable floor here

`.bots teleport Trailbot 8564.36 -4817.12` (bot on map 0) -> **z 94.8**; the same call at Narinth's x,y
-> **z 124.4**, while the walkable terrace at that x,y is 45.546204. `ResolveGroundHeight` is
`GetStaticHeight(..., MAX_HEIGHT)` (`src/server/game/Bots/BotCommands.cpp:313`), the top *static*
surface - a roof/canopy the player cannot stand on in this hub. Do not author hub spawns from it.

### Her runtime object (`.npc info` on the targeted creature, from the client)

```
Name: Archmage Celindra       SpawnID: 11800212   Entry: 261304
NPC Flags: 17                 Level: 83
Movement type: Hover (InitiallyEnabled: false, ...)
PhaseID: 0   PhaseGroup: 0
Position: 8564.360352 -4817.120117 71.762398
```
So the server really does keep her at 71.762398 - floating 26 yd above the terrace at her x,y.

## Reachability attempts (deterministic: all failed)

| from (server `.gps`) | distance to her row | result |
|---|---|---|
| 8566.289 -4817.048 72.302505 | 2.28 yd | `UnitIsVisible("target")` **nil**, interact key does nothing |
| 8565.283 -4818.039 71.55904 | 1.32 yd | `f` -> **"You need to be closer to interact with that target."** (ERR_TOO_FAR); `UnitDistanceSquared`=0 / `UnitIsVisible`=true / `CheckInteractDistance`=true are secret-value artifacts, the interact still fails |
| 8564.36 -4817.12 45.650917 (terrace, her own x,y) | 26.1 yd | no gossip |

So from the nearest surface a player can occupy she is either 26 yd away (above) or the client refuses
the interact at 1.32 yd. **No position a player can occupy opens her gossip -> genuinely unreachable.**

## The fix

`sql/updates/world/master/2026_10_08_11_world_silvermoon_celindra_ground.sql` (id from
`wow-sql-migration next --db world --stream tree`), **x,y kept** (the retail pin):

```sql
UPDATE `creature` SET `position_z` = 45.650917 WHERE `guid` = 11800212;
```

Boot applied it (SQL-only restart) and the read-back:
```
guid     position_x position_y position_z
11800212 8564.36    -4817.12   45.6509
```
`wow-sql-migration ledger --db world` -> `newest=2026_10_08_11_world_silvermoon_celindra_ground.sql rows=190 pending=0`.

### Proof at her authored x,y, after the fix

Character at **8564.36 -4817.12 45.65152** (her x,y, on the terrace), `/target Archmage Celindra` +
the interact key -> the **trainer frame titled "Archmage Celindra"** opens (Filter + Train buttons, an
empty list for the level-9 Warrior - the client/level filter drops every portal spell for a Warrior;
the 2-spell list for a Mage is already proven in `docs/evidence/332-portal-trainers/README.md`
Tier 2 and depends on `trainer_spell`, not the spawn). Screenshot: `fix-frame-nooverlay.png`.

Note the terrace is subzone 16079 The Bazaar (the client's Area at both 71.55 and 45.65); the row's
`zoneId`/`areaId` (15969/16082 Murder Row) are metadata and were left untouched.

## Verdict

**No, 261304 was not interactable at any position a player could occupy; fixed.** Her x,y kept, z set
to the standable surface at that x,y (the terrace, 45.650917). The earlier "unreachable" reading was
**correct** (a character teleported to her z falls 26 yd), not a teleport artifact - what was wrong was
the authored z, which the 2026-10-03 probe took from a landing 2.4 yd off the pin.

## Raw windows

`RAW-WINDOWS.md` (screenshots + GM.log archived outside the tree).
