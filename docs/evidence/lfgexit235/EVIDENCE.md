# evidence — slice `lfgexit235` (roadmap items 235 + 236), continuation run

**State at the budget stop: the WIP is REBASED, the FIX IS NOT BUILT, and of the four owed runs exactly
one was measured (235's staged no-move case, on the pre-fix binary).** Everything else is named as not
reached below rather than left ambiguous. The stack was torn down after this commit (`op=rm`); the
branch, `stacks/lfgexit235/logs/` and `stacks/lfgexit235/client-evidence/` survive.

## 1. Rebase onto the current `bots` — clean, both sides kept

```
$ git -C stacks/lfgexit235/tree log --oneline -2
85fcf804bb WIP lfgexit235 (items 235+236): the LFG exit/entry resolution and the re-queue fixes - UNBUILT, UNVERIFIED, ...
5cd95a7a6d docs/evidence: item 265 — the LFG teleport split the party across two instances of the run's map
$ git -C stacks/lfgexit235/tree show HEAD:src/server/game/DungeonFinding/LFGMgr.cpp | grep -n "InstanceId = instanceId\|Optional<uint32> instanceId\|GetGoBackTrigger"
1580:        Optional<uint32> instanceId;
1533:            ? sObjectMgr->GetGoBackTrigger(player->GetMapId()) : nullptr;
1631:            if (AreaTriggerTeleport const* back = sObjectMgr->GetGoBackTrigger(player->GetMapId()))
1656:        if (!player->TeleportTo({ .Location = WorldLocation(mapid, x, y, z, orientation), .InstanceId = instanceId, .LfgDungeonsId = dungeon->id }))
```

`git rebase bots` reported `Successfully rebased and updated refs/heads/slice/lfgexit235` — **no
conflict**, nothing to take a side on: patch 0260's hunks live inside the *inside-member loop* of
`LFGMgr::TeleportPlayer` (the `Optional<uint32> instanceId` capture + the `.InstanceId` on the LFG
teleport destination), the 235/236 hunks in the *exit* path of the same function and in
`Player.h/.cpp`, `LFGQueue.cpp`, `BotLfgMgr.cpp`. HEAD^ == `5cd95a7a6d43` == the live tree's tip.
The pre-rebase WIP is kept as tag `wip-backup` (`18f7835d8e`).

## 2. Which binary produced which number

The deployed binary of the pre-fix arm is the `bots` tip (it *contains* patch 0260, and does **not**
contain the WIP):

```
$ (in the slice's worldserver) for pat in "map's own exit trigger" "exactly one member stays" "is not a way out" "for its own dungeon(s)"; do grep -a -c "$pat" /usr/local/bin/worldserver; done
map's own exit trigger => 0
exactly one member stays => 0
is not a way out => 0
for its own dungeon(s) => 0
grep -a -o -m1 'is being teleported out[^"]*'
is being teleported out. Current Map {} - Expected Map {}
```
banner: `TrinityCore rev. 5cd95a7a6d43 2026-09-29 23:24:20 -0700 (bots branch)`.

## 3. Arm 235, the staged case (in-instance `character_battleground_data.joinMapId`) — MEASURED, pre-fix

The WIP's §1.4 staging, done end to end. Pre-state, all five members off-instance (query of
`characters` + `character_battleground_data` while the party stood in map 43, instance 1):

```
guid name   map instance_id  x        y         z        joinMapId jx        jy        jz
2    Amelia 43  1            -158.441 131.601   -74.255  1         -733.724  -2228.73  17.904
12   Nolen  43  1            -145.715 136.175   -72.53   870       751.695   -340.48   137.45
17   Dallin 43  2            -162.186 134.914   -74.255  0         -9089.884 -190.41   70.891
35   Quiver 43  2            -160.028 136.343   -74.255  43        -160.028  136.343   -74.255
36   Thorin 43  2            -162.886 133.89    -74.255  0         -6317.85  310.711   378.728
```

(note: the WIP's "every bot's entry point is off-instance **map 0**" is one map too narrow — Nolen's
is 870 and two are map 1; Quiver's row is the earlier attempt of this same staging.)

Staged while she was offline (the login path reads it: `Player::_LoadBGData`):

```sql
UPDATE character_battleground_data SET joinMapId=43, joinX=-158.441, joinY=131.601, joinZ=-74.255, joinO=5.8469 WHERE guid=2;
```
`/camp` (client logs out, saves her at map 43 / instance 1), UPDATE, character list → Enter World →
`GetInstanceInfo()` in the client = `Wailing Caverns party 1 Normal 5 0 false 43 5 nil false` (inside
instance 43/5, LFG mode `lfgparty/teleport`). Then the human's way out, `/run C_PartyInfo.LeaveParty()`:

```
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-00000000002] Method: 2 Kicker: [0000000000000000] Reason: 
Player Amelia is being teleported out. Current Map 43 - Expected Map 43
```

and she did **not move**: the client's own screenshot 6 s later reads
`You are not in this instance's group. You will be teleported to the nearest graveyard in 48 Seconds.`
— she is still standing in The Wailing Caverns (`client-evidence/20260929-234243-r1a-after-exit.png`),
and after that countdown the instance's own rule puts her on the *instance's* graveyard, still map 43
(`client-evidence/20260929-234336-r1a-ejected.png`, `GetInstanceInfo()` still `… 43 5 …`). That is the
no-move exit the row describes: the exit took the *stored* entry point, which was on the run's map.

Counts for this arm's window (`server-r1-exit.log`; `Result: 6` = `LFG_TELEPORT_RESULT_NO_RETURN_LOCATION`):
`Result6=0  heals=0  teleport_out=1  teleport_in=0` — the arm has no entry teleport at all (the run was
the one the earlier restart resurrected, not a fresh finder run), so Main's "post-rebase `Result: 0` for a
member already inside" proof was **not reached**; and no heals in this window (the run held 2 live
members: Amelia + Nolen — the other three were offline group members and are not teleported).

## 4. Not reached (named, not implied)

* **235's party arm on the pre-fix binary** (the `§1.1` shape re-measured on the 0260 binary: the whole
  party rolled out by `ResolveHeadlessDungeonRun` → `LeaveDungeonRun`). Two attempts: the resurrected
  run's *player* LFG state was NONE (only the *group's* `lfg_data` row survived), so
  `CheckHumanDungeonRuns` never tracked it and no roll-out followed the human's departure; and the fresh
  finder run that was started for it stalled — the offline-pool fill could not seat 3 of its re-woken
  bots (`Reused pool bot '<x>' was not seated in the wait of 'Amelia' (dungeon 1) within 10 s`) while a
  stale headless run still held them (`Bot 'Nolen' … in the dungeon run`, group 1, unable to be swept
  because two of its members were offline and `allBots` was false). The stale group was then cleared
  (`DELETE FROM group_member/lfg_data`, all map-43 characters moved to map 1, worldserver restarted,
  boot clean: `Missing name`/`ASSERTION` count 0), and the client was back outdoors in world as Amelia
  (map 1, `Kalimdor none 0 0 false 1 0 nil false`) with the Dungeon Finder reopened when the budget
  stopped. §1.1's five lines (binary `3e7cabbcb4b8`) are extracted beside this file.
* **235's post-fix arm** — the fix was never built (`op=build` not run in this continuation).
* **Item 236, both arms** — not run: no `Bot.Dungeon.QueueWithoutPlayer = 1` flip + restart, no fresh
  DUNGEON-state run, so neither the pre-fix `could not re-queue: the finder refused the group join`
  line nor the post-fix `… for its own dungeon(s) …` / `exactly one member stays pending` /
  `Proposal N is complete` lines exist.
* The entry-half repair line (`entered the run from an instance map, so the entry point … is not a way
  out`) — not reached; it needs a member *inside an instance* at an entry teleport, and this run had no
  entry teleport.

## 5. Patch 0225's rows (the correction the row's parenthetical needs)

Measured from the data: `ObjectMgr::GetGoBackTrigger(map)` is the `areatrigger_teleport` row whose
`PortLoc` lies on the parent map **and whose client `AreaTrigger` DB2 record has `ContinentID == map`**.
Patch 0225 (`sql/updates/world/master/2026_09_30_02_world_dungeon_entrance_triggers.sql`) adds 48 rows
whose `AreaTrigger` ids have `ContinentID 0` — its own header says an unplaced id can never be taken for
a map's EXIT trigger. They are therefore **entrance** links (`GetMapEntranceTrigger`), never an exit:

| map | exit trigger (placed, older row) | `world_safe_locs` | lands on |
|---|---|---|---|
| 34 Stormwind Stockade | 503 "Stormwind Low Prison Exit Target" | 3618 | map 0 (-8766.11, 845.499, 87.9952) |
| 43 Wailing Caverns | 226 "Wailing Caverns Exit Target" | 3604 | map 1 |

Row parenthetical should read: *the exit resolves through the map's own **placed** exit trigger
(`GetGoBackTrigger`, e.g. 34→503 → `world_safe_locs` 3618, 43→226 → 3604); patch 0225's 48
`ContinentID 0` rows are entrance links and can never be one. A map with no placed row falls back to
the stored entry point.* Which path tonight's run exercised: **only the fallback** (`Expected Map 43` =
the stored in-instance entry point); the trigger path was not exercised because the fix is unbuilt.

## 6. Traps measured tonight (reuse these)

* `.tele <game_tele name>` does **not** move a character standing inside an instance in this build —
  `.tele WailingCaverns` and `.tele Crossroads` both returned silently and `GetInstanceInfo()` still
  read `Wailing Caverns party 1 Normal 5 0 false 43 5`; repositioning her reliably meant editing
  `characters` (map/instance_id/position) **while offline**, which the next login honours.
* `.bots logout`/`login` is **not** a way to stage a *bot*: the logout hook removes it from its run
  (`Bot 'Quiver' left the dungeon run of group Party-0-…`) and the pool then evicts the re-login
  (`Bot 'Quiver' is online beyond Bot.AutoLogin.Max = 5; logging it out`). The human's relog is the
  usable route; the slice's `Bot.AutoLogin.Max` was raised 5 → 12 (slice config only, not the tree) so
  the fill's own bots and the staging do not fight.
* Between arms, reset as Main's fixture note says: stop the slice worldserver, `DELETE FROM
  group_member`/`lfg_data` (+ `groups`, which is the table name here), clear every character left on an
  instance map (`UPDATE characters SET map=1, instance_id=0, … WHERE map=43`), then start it again; the
  client's `type` also needs `xdotool windowfocus` (a lost focus silently eats chat commands — two
  `.tele`s above were almost certainly that, not a server refusal).
* `client.sh <slice> read` (the item-243 bar) fails in this stack: `{"ok": false, "error": "expected
  maxval 255, got 65535"}`; `GetInstanceInfo()` via `/run print(...)` is the cheap, decisive
  client-side map/instance probe instead (`… none … 1 0 …` outdoors vs `… party … 43 N …` inside).

---

# Continuation run 3 — THE FIX IS BUILT, and arm 235's staged case PASSES post-fix

## 7. The build (first time the WIP compiled)

Stood a fresh stack on the branch (`op=new branch=slice/lfgexit235`; the branch already existed, so the
worktree was created from a temp ref at the same commit and the branch re-created at it — the temp refs
were then deleted; `slice/lfgexit235` is the only branch again). Worktree at creation: `41d2b04ad2` on
top of `85fcf804bb`.

**One compile error, and it is the WIP's, not the reader's:** `LFGMgr.cpp:1640:35: fatal error: use of
undeclared identifier 'back'` — the pointer was declared in the `if` initializer
(`if (AreaTriggerTeleport const* back = …)`) and the log line below used it outside that scope. Fixed by
hoisting it (`AreaTriggerTeleport const* back = sObjectMgr->GetGoBackTrigger(player->GetMapId()); if
(back) …`) — behaviour identical. Commit `fefd900c86` ("hoist the exit-trigger pointer out of the
if-initializer"). Rebuild: `EXIT=0`, `worldserver: deployed to wow-lfgexit235-worldserver (49M)`.

Build proof on the **deployed** binary (`/usr/local/bin/worldserver` in the slice's container):

```
map's own exit trigger => 1
exactly one member stays => 1
is not a way out => 1
for its own dungeon(s) => 1
is being teleported out. Current Map {} - Expected Map {} ({} at {}, {}, {})
Proposal {} is complete (dungeon {}): {} member(s) accepted, the group is made.
```

banner: `TrinityCore rev. 41d2b04ad24c+ 2026-09-29 23:52:35 -0700 (slice/lfgexit235 branch) (Linux,
x86_64, Release, Static) (worldserver-daemon)` — the `+` is the compile-fix edit before it was committed;
`fefd900c86` is that commit. Pre-fix the same four greps were 0 (§2).

## 8. Arm 235, the staged case — POST-FIX, PASSES

**Fixture.** The fresh slice's `characters` DB carried no run at all (no `group_member`, no `lfg_data`,
no `groups`; Amelia outdoors on map 1), so the staged shape was built by hand — the same shape §3's
resurrected run had (a *group* LFG row for a run whose bots are no longer connected):

```sql
-- worldserver stopped for all of this, then started again
DELETE FROM lfg_data; DELETE FROM group_member; DELETE FROM `groups`;
INSERT INTO `groups` (guid,leaderGuid,…,groupType,…) VALUES (2,2,…,8,…);   -- 8 = GROUP_FLAG_LFG
INSERT INTO group_member (guid,memberGuid) VALUES (2,2),(2,15),(2,16),(2,17),(2,18);  -- 4 OFFLINE bots
INSERT INTO lfg_data (guid,dungeon,state) VALUES (2,1,5);                  -- LFG dungeon 1 = Wailing Caverns (map 43), state 5 = LFG_STATE_DUNGEON
UPDATE characters SET map=43, instance_id=1, position_x=-158.441, position_y=131.601, position_z=-74.255 WHERE guid=2;
UPDATE character_battleground_data SET joinMapId=43, joinX=-158.441, joinY=131.601, joinZ=-74.255, joinO=5.8469 WHERE guid=2;
```

LFG dungeon id 1 = Wailing Caverns / map 43 comes from the client's `LFGDungeons` DB2 (`wow_db2 find
LFGDungeons --where MapID=43` -> `ID 1`), which is also what §3's `(dungeon 1)` wait line meant. The
hand-written `instance_id 1` is **not** honoured verbatim: the core mints its own instance for the map at
login (the client read `43 5` inside, below). Boot clean: `Missing name` 0, `ASSERTION` 0.

**Pre-state, client's own words** (`/run print(GetInstanceInfo())`, screenshot
`client-evidence/20260930-000145-r2-inside.png`; party frames Halian/Dallin/Bruce, zone "The Wailing
Caverns", `/wth overlay` reads `GetLFGMode(1) lfgparty/teleport  GetPartyLFGID 1`):

```
Wailing Caverns party 1 Normal 5 0 false 43 5 1 false
```

**Trigger** — typed through the client, `/run C_PartyInfo.LeaveParty()`; it landed on the first try (the
window-focus fix in `client.sh type` works — that is the live check that was owed on it).

**Server lines, verbatim** (`stacks/lfgexit235/logs/worldserver/Server.log:1465-1466`):

```
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-00000000002] Method: 2 Kicker: [0000000000000000] Reason: 
Player Amelia is being teleported out. Current Map 43 - Expected Map 1 (the map's own exit trigger at -738.462, -2217.8, 16.919)
```

**Post-state, client's own words** — she MOVED. Screenshots `20260930-000157-r2-after-leave.png` and
`20260930-000208-r2-outside-probe.png`: zone text "Cavern of Mists" (the WC cave mouth on Kalimdor),
Barrens minimap, chat `You leave the group.` / `You are no longer queued.`, and the fresh probe:

```
Kalimdor none 0 5 0 false 1 0 1 false
```

(map 1, `none` = not in an instance; the pre-fix arm read `Wailing Caverns party 1 Normal 5 0 false 43 5`
and the countdown `You are not in this instance's group…` instead.)

**Exit path taken:** the map's own placed exit trigger — `GetGoBackTrigger(43)` = areatrigger 226
("Wailing Caverns Exit Target") -> map 1 at `(-738.462, -2217.8, 16.919)`. **The stored entry point was
not used**, which is the whole point: the entry point here was captured *on map 43* (the staging), i.e.
the pre-fix no-op. 43 -> 226; 503/3618 is map 34 and is not this arm.

**Counts for this arm's window** (`Server.log`): `Result: 6` = **0**, `is being teleported out` = 1,
`teleported in` = 0, `not a way out` = 0, `exit trigger` = 1. The arm has **no entry teleport at all**
(the run was staged, not entered through the finder), so the WIP's *entry-half* line (`… entered the run
from an instance map … is not a way out`) stays **untriggered** — it needs a member standing inside an
instance at an *entry* teleport.

## 9. Not reached this run (named, with the exact gate)

* **235's party arm** (fresh finder run; the human leaves and the party rolls out behind her). Gate: a
  run created by the *finder* needs the human to queue in the Dungeon Finder client-side and the pool
  fill to seat bots in that wait (`CheckHumanDungeonRuns` only tracks runs whose *player* LFG state is
  not NONE — why §3's resurrected run rolled nobody out). Not attempted: the budget went to the
  first-ever build of the WIP, the compile fix and §8.
* **Item 236, both arms** (a re-queue carrying the run's own dungeon set): gate: a live run whose human
  leaves with `Bot.Dungeon.QueueWithoutPlayer = 1`, so `BotLfgMgr::RequeueDungeonRun` fires. Needs the
  same finder run as the party arm. The strings are in the binary (§7) but not one of them has fired:
  `for its own dungeon(s)` and `exactly one member stays` count **0 in the log** so far.
* Both are one harness away from reachable and neither needs new code — only the client-side Dungeon
  Finder queue plus a fill (the recipe the earlier attempt used; its screenshots are
  `lfgexit235-logs-20260929-235245/client-evidence/14-ready-queue.png … 22-indungeon.png`).

Reproduce §8 from scratch: `op=new branch=slice/lfgexit235 withClient=true`, `op=build`, the SQL above
with the worldserver stopped, `client.sh lfgexit235 launch && client.sh lfgexit235 enter-world`,
`type /run C_PartyInfo.LeaveParty()`, then `type /run print(GetInstanceInfo())`.
