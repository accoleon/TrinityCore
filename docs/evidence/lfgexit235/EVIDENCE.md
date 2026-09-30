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

---

# Continuation run 4 — the finder run is real, and arm 235's PARTY case PASSES

The stack: `stacks/lfgexit235d`, stood on `branch=slice/lfgexit235 withClient=true` from **`92bc4a928b`**
(the branch existed, so it was renamed aside, re-created at the same rev by `op=new --from 92bc4a928b`,
and the temp name deleted afterwards). `op=build` on the fresh worktree: the deployed
`/usr/local/bin/worldserver` carries all four fix strings (each `grep -a -c` = 1) and
`is being teleported out. Current Map {} - Expected Map {} ({} at {}, {}, {})` +
`Proposal {} is complete (dungeon {}): {} member(s) accepted, the group is made.`
banner: `TrinityCore rev. 92bc4a928bf7 2026-09-30 00:02:50 -0700 (slice/lfgexit235 branch)` — **no `+`**:
the tree is exactly the committed rev, so this run's numbers belong to `92bc4a928b` verbatim.

## 10. Arm 235, the PARTY case (finder-created run) — PASSES

### 10.1 Fixture and the reset that was not needed

Fresh slice off the DB template: `group_member`, `lfg_data` and `groups` were **empty**, every character
was off-instance, and the slice's own `Bot.AutoLogin.Max = 12` (the pool: 23 `enabled` roster rows, 12
online; 6 parked). Amelia (guid 2, level 17, paladin, `chromieTimeExpansionId 5` cata) is the human; the
roster's levels are 15…60 with eight `enabled` rows at ≤ 20 (`Bot.Dungeon.MaxLevelDelta = 3` over a level-17
human), so the fill had candidates of its own and no conf key had to be touched for this arm.
`Server.log` boot: `Missing name` 0, `ASSERTION` 0. Nothing was reset between the template and this arm;
the fixture *is* the template plus the two client-side clicks below.

### 10.2 The human queues through the Dungeon Finder (client-side, as the gate requires)

```
type "/run ToggleLFDParentFrame()"                # the finder opens (the recipe /wth queue documents)
click 437 229                                     # Type: dropdown
click 430 270                                     # -> Specific Dungeons
xdotool ... mousemove 400 400; click --repeat 13 5   # scroll the list down to the Classic group
# the list arrives with "Wailing Caverns" ALREADY ticked (the client template keeps the previous
# session's tick - the item-256 trap, here in the run's favour); no other row is ticked
click 383 495                                     # ScenarioQueueFrameFindGroupButton (factor 0.9375)
```

and the server answered the client's own join, on the first click (`Server.log:1734-1740`):

```
CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 5, Dungeons: 1
SMSG_LFG_JOIN_RESULT [Player: Amelia Player-1-00000002, Account: 1] checkResult: 0 checkValue: 0
Player-1-00000002 joined (player), Members: Amelia. Dungeons (1): 1
```

The pool fill then seated four of the slice's own bots into that wait — each on its own join, no command:

```
SMSG_LFG_JOIN_RESULT [Player: Conjurus Player-1-00000017, Account: 19] checkResult: 0 checkValue: 0
Player-1-00000017 joined (player), Members: Conjurus. Dungeons (1): 1        # + Nolen, Quiver, Dallin
```

The proposal was formed and the ready dialog came up on the client
(`client-evidence/20260930-003908-a1-08-popup.png`: "A group has been formed / Wailing Caverns",
`Your Role: Healer`; the harness overlay read `GetLFGMode(1) proposal/unaccepted`). The dialog's enter
button at (583,304) is what answers the proposal for the human:

```
Player-1-00000002, Proposal 2, Selection: true
Proposal 2 is complete (dungeon 1): 5 member(s) accepted, the group is made.
Player Amelia is being teleported in to map 43 (x: -158.441, y: 131.601, z: -74.2552) Result: 0
Player Nolen is being teleported in to map 43 (x: -158.441, y: 131.601, z: -74.2552) Result: 0
Player Dallin is being teleported in to map 43 (x: -158.441, y: 131.601, z: -74.2552) Result: 0
Player Conjurus is being teleported in to map 43 (x: -158.441, y: 131.601, z: -74.2552) Result: 0
Player Quiver is being teleported in to map 43 (x: -158.441, y: 131.601, z: -74.2552) Result: 0
```

(NB: that `Proposal ... is complete` belongs to the **fresh** finder proposal — it proves the line fires
and reads correctly, but it is *not* item 236's arm: the 236 completion has to come out of a *re-queue*,
§12.)

**Pre-state, the client's own words** (`client-evidence/20260930-004001-a1-10-inside-prestate.png`):

```
Wailing Caverns party 1 Normal 5 0 false 43 5 1 false
```

with `GetLFGMode(1) lfgparty/teleport  GetPartyLFGID 1`, zone text "The Wailing Caverns", and the chat
`Quiver/Conjurus/Nolen/Dallin has joined the instance group.` / `Amelia is now the leader of your group!`.

### 10.3 The human leaves — and the party follows her out

Trigger, typed into the client: `/run C_PartyInfo.LeaveParty()`. Verbatim `Server.log:5134-5200`:

```
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-00000000002] Method: 2 Kicker: [0000000000000000] Reason: 
Player Amelia is being teleported out. Current Map 43 - Expected Map 1 (the map's own exit trigger at -738.462, -2217.8, 16.919)
The dungeon 1 run of group Party-0-000000000001 has no human player any more (the human player 'Amelia' left it); 4 bot member(s) are still in it (the human it was tracked for: 'Amelia'). Bot.Dungeon.QueueWithoutPlayer = 0: they leave the run too, without the deserter a departure would earn.
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-00000017] Method: 0 Kicker: [0000000000000000] Reason: the human player 'Amelia' left it
Player Conjurus is being teleported out. Current Map 43 - Expected Map 1 (the map's own exit trigger at -738.462, -2217.8, 16.919)
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-0000000C] Method: 0 Kicker: [0000000000000000] Reason: the human player 'Amelia' left it
Player Nolen is being teleported out. Current Map 43 - Expected Map 1 (the map's own exit trigger at -738.462, -2217.8, 16.919)
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-00000011] Method: 0 Kicker: [0000000000000000] Reason: the human player 'Amelia' left it
Player Dallin is being teleported out. Current Map 43 - Expected Map 1 (the map's own exit trigger at -738.462, -2217.8, 16.919)
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-00000023] Method: 0 Kicker: [0000000000000000] Reason: the human player 'Amelia' left it
Player Quiver is being teleported out. Current Map 43 - Expected Map 1 (the map's own exit trigger at -738.462, -2217.8, 16.919)
LFGScripts::OnDisband [Party-0-000000000001]
```

and each bot landed, one by one, back on the world map (`Server.log`, same window):

```
Bot 'Quiver' is back on world map 1; resuming guide route 'Leveling Guides\Legion (10-70)\Rogue Pickpocketing Quest Line' at step 0/48 (the instance left the cursor untouched)
Bot 'Conjurus' is back on world map 1; resuming guide route '…' at step 0/48 (the instance left the cursor untouched)
Bot 'Dallin' is back on world map 1; resuming guide route 'Leveling Guides\Starter Guides\Human Starter' at step 14/185 (the instance left the cursor untouched)
Bot 'Nolen' is back on world map 1; resuming guide route 'Leveling Guides\Pandaria (10-70)\Operation: Shieldwall' at step 286/286 (the instance left the cursor untouched)
instance run: 0 pull(s), 0 death(s) - group Party-0-000000000001 on LFG dungeon 1 map 43, 32 s, 1 creature(s) killed (the group is gone); the party is out of the run
```

**Post-state, the client's own words** (`client-evidence/20260930-004035-a1-11-outside.png`):

```
Kalimdor none 0 0 false 1 0 nil false
```

chat `You leave the group.` / `You are no longer queued.` / `Changed Channel: 1. General - Northern
Barrens`, zone text "Cavern of Mists" (the Wailing Caverns cave mouth on Kalimdor), and the overlay's
`GetLFGMode(1) nil  GetPartyLFGID nil` — she is out of the instance and out of the finder.

**Exit path taken:** the map's own **placed exit trigger** — `GetGoBackTrigger(43)` = areatrigger 226
("Wailing Caverns Exit Target") -> map 1 at `(-738.462, -2217.8, 16.919)` — for **all five** members,
the human and the four bots. The stored entry points were *not* taken (each member's entry point was
off-instance and different: Amelia's was Kalimdor, Nolen's map 870, …); the trigger's own landing point
is where the client's `GetInstanceInfo()` reads `Kalimdor`, which is the checksum for this arm.

**Counts for this arm's window** (the whole `Server.log` from the slice's boot to the arm's end; the
slice had no earlier arm): `Result: 6` = **0**, `Result: 4` = **0**, `is being teleported out` = 5,
`is being teleported in` = 5, `the map's own exit trigger` = 5, `entered the run from an instance map`
(= the entry-half repair line) = 0 — the members entered the run from the open world, so the entry half
never had an instance-map entry point to repair here, exactly as §8's staged arm predicted.

Artefacts: `client-evidence/20260930-003908-a1-08-popup.png` (the ready dialog + the overlay's
`proposal/unaccepted`), `…-004001-a1-10-inside-prestate.png` (inside, `43 5 1`),
`…-004035-a1-11-outside.png` (outside, `1 0 nil`), plus the queue recipe frames
`…-003757-a1-02-typedropdown.png`, `…-003805-a1-03-specific.png`, `…-003841-a1-06-classic.png`
(the ticked Wailing Caverns row).

**One trap measured on this arm's teardown: `reload config` re-initialises the logger and truncates
`Server.log`.** §10's line numbers are those of the file as it stood when the arm ended (5134-5200) and
its counts were taken then; after `reload config` (needed to flip `Bot.Dungeon.QueueWithoutPlayer` for
§11) the file restarts empty, and the arm's lines exist only in the quotes above and in this file's
`arm235-prefix-lines.txt`-style transcript. Nothing was rebuilt or restarted meanwhile. For §11-§12 the
windows are copied out to `stacks/lfgexit235d/logs/evidence-windows/` **before** any reload
(`run2-arm2-requeue.log`, `run3-arm3-proposal.log`), which `op=rm` archives with the logs.

## 11. Item 236, arm 1 — the re-queue carries the run's dungeon set — PASSES

**Fixture.** Same slice, same client. Between §10 and this arm: the server was stopped for nothing; the
conf got `Bot.Dungeon.QueueWithoutPlayer = 0 -> 1` (slice conf only, `stacks/lfgexit235d/configs/worldserver.conf:4501`;
the key already exists in the tree's `worldserver.conf.dist:5957`, so no `Missing name` flood — the boot's
`Missing name` count is still 0) and the report was applied with the console's `reload config`
(`.bots dungeon status` then reads `QueueWithoutPlayer = 1`). Amelia's **deserter aura (71041) and the
random-dungeon cooldown (71328)** — the price of leaving §10's run — were cleared out of band with the
worldserver's own table (`DELETE FROM character_aura WHERE guid=2 AND spell IN (71041,71328)` plus
`character_spell_cooldown`, while she was offline; the client had refused a join with `checkResult: 34`
before this). `group_member`/`lfg_data`/`groups` were empty; every character was on map 0/1. She was
re-queued through the client exactly as in §10.2 (Type -> Specific Dungeons -> the still-ticked Wailing
Caverns -> Find Group), `CMSG_DF_JOIN ... roles: 5, Dungeons: 1` -> `checkResult: 0` -> `joined (player)`,
the fill seated the same four bots, `Proposal 3 is complete (dungeon 1): 5 member(s) accepted, the group is
made.` and all five entered (`… is being teleported in to map 43 … Result: 0`).

**Trigger:** `/run C_PartyInfo.LeaveParty()` with her inside map 43. Verbatim
(`stacks/lfgexit235d/logs/evidence-windows/run2-arm2-requeue.log:3065,3084,3102`):

```
Player Amelia is being teleported out. Current Map 43 - Expected Map 1 (the map's own exit trigger at -738.462, -2217.8, 16.919)
The dungeon 1 run of group Party-0-000000000002 has no human player any more (the human player 'Amelia' left it); 4 bot member(s) are still in it (the human it was tracked for: 'Amelia'). Bot.Dungeon.QueueWithoutPlayer = 1: they re-queue in the finder to find the roles the party is missing.
The dungeon 1 run of group Party-0-000000000002 re-queued in the finder as Tank (state rolecheck) for its own dungeon(s) 1 to find the roles the party is missing; its bots keep their seats.
```

**The dungeon set it carried is `1`** (Wailing Caverns, map 43): `for its own dungeon(s) 1` — the pre-fix
build's line had no set at all (`lfg::LfgDungeonSet dungeons;` empty, so `JoinLfg` returned before its
`isContinue` branch and the run queued *nothing*; the string `for its own dungeon(s)` counts **0** in the
pre-fix log of §7-§9). The re-queue landed in `state rolecheck`, and the bots answered it
(`Bot 'Dallin'/'Nolen'/'Quiver' answered the LFG role check of group Party-0-000000000002 with roles 0x09
(Dps, Leader)`, `… as Tank`), so the group's own entry was then `queued` for dungeon 1 (`.bots dungeon
status`: `Bots: 14 logged in, 4 queued by this manager (queued 4, …)`, all four `| queued | … | 1 |`).

## 12. Item 236, arm 2 — the proposal completes — PASSES, with the entry teleport's `Result: 6` named

**Fixture.** Same slice, same `QueueWithoutPlayer = 1` run as §11 (the group of four bots stayed queued for
dungeon 1). The missing role was the human's (Healer) — and the finder's own filler only fills *human*
waits (`BotLfgMgr::PlanFill` walks `!IsBotSession()` sessions only; `Bot.Dungeon.DungeonId = 0` also leaves
the `QueueWithoutPlayer` party nowhere to queue, `Only 0/5 bots could be seated for the dungeon 1 queue: …
10 outside its era, 4 by the queue's own gates` — measured on the reload). So the missing Healer was
supplied the honest way: the human re-queued through the client for her own dungeon 1 as a solo healer
(the deserter aura cleared again as in §11, client relaunched into the world, same four clicks), which
put a *second* queue entry (her) beside the re-queued group — exactly "the finder only has to find the
roles the party is missing".

**Trigger:** the ready dialog's enter button, as in §10.2. Verbatim
(`stacks/lfgexit235d/logs/evidence-windows/run3-arm3-proposal.log:410,442,474,506,662-663`):

```
Player-1-0000000C, Proposal 4, Selection: true          # Nolen, the re-queued group's DPS
Player-1-00000017, Proposal 4, Selection: true          # Conjurus, Tank
Player-1-00000011, Proposal 4, Selection: true          # Dallin, Dps
Player-1-00000023, Proposal 4, Selection: true          # Quiver, Dps
Player-1-00000002, Proposal 4, Selection: true          # the human, Healer - via the ready dialog
Proposal 4 is complete (dungeon 1): 5 member(s) accepted, the group is made.
```

`LFGScripts::OnAddMember [Party-0-000000000002]: added [Player-1-00000002] leader [Player-1-00000017]
gstate: 3, state: 5` and the group went back in: `Player Amelia is being teleported in to map 43 (…)
Result: 0`, with the four bots recorded as members of the run again (`Bot 'Quiver' is in a dungeon run:
group Party-0-000000000002, LFG dungeon 1, map 43, 4 member(s), puller 'Conjurus'`, guide
`Dungeon Guides\Classic Dungeons\Wailing Caverns`, 64 steps, and each bot `following 'Amelia'`).

**`Result: 6` count for this arm: 4 — and it is the code's own, explained case, not a split.** The four
bots were *still standing inside map 43* (the re-queue keeps their seats; they never left the instance),
so the new run's entry teleport to the same map was refused and the manager kept them instead of
stranding them (`…:728-745`):

```
SMSG_LFG_TELEPORT_DENIED [Player: Nolen Player-1-0000000C, Account: 9] reason: 6
Player Nolen was refused the teleport into dungeon 1 (map 43): it is on map 43 at (-103.22962, 225.91612, -88.05841), teleport state 0, in world true. Result: 6.
Keeping Nolen in the group of dungeon 1: it already stands on the run's map 43 (true) and/or its teleport was still in flight (false), so the refused teleport stranded nothing.
```

(x4, one per bot). The group was **not** split, no bot was parked by the stuck handler, and the run is
live in the log — the `Result: 6` here is a map-to-itself teleport the refusal handler owns. The arm's
own gate (the proposal completing) is the `is complete` line above; a reader reproducing a *clean* party
entry must send the re-queued bots out of the instance first (or accept this shape).

**Not fired: `exactly one member stays pending` (count 0 in both windows).** The LFGQueue hunk is guarded
by `!proposal.isNew` and `proposal.isNew = numLfgGroups != 1 || sLFGMgr->GetOldState(gguid) !=
LFG_STATE_DUNGEON` (`LFGQueue.cpp:539`); proposal 4 was a **two-entry** match (the re-queued group's entry
plus the human's), so `isNew` was true, every member was pending from the start and every one of them
answered — no auto-accepted-but-unanswerable proposal existed to rescue. The hunk's own trigger is a
*re-check of one group's entry* (all of `check` in one LFG group, its old state `DUNGEON`), which is the
"re-match the finder never does" the hunk's comment describes; the next reader should reach it by making
the re-queued group's entry be re-checked alone (e.g. a first proposal that fails or times out, so
`LFGQueue::Update` re-adds the group's members and re-checks that single entry). `RequeueDungeonRun` has
exactly one caller (`ResolveHeadlessDungeonRun`, `BotLfgMgr.cpp:1403`), so any shape starts with a human
leaving a run.

**Post-state, the client's own words** (`client-evidence/20260930-004824-a3-07-in-dungeon-poststate.png`):

```
Wailing Caverns party 1 Normal 5 0 false 43 5 1 false
```

zone "The Wailing Caverns", overlay `GetLFGMode(1) lfgparty/teleport  GetPartyLFGID 1`, the four bots
drawn in her party frames and following her in the instance (Nolen/Dallin/Quiver beside her, Conjurus the
puller), the Wailing Caverns objectives panel open — so the completed group is a *live* run, not a
bookkeeping state.

**Counts per window** (`evidence-windows/` snapshots, taken before each reload):

| window | `Result: 6` | `is being teleported out` | `for its own dungeon(s)` | `exactly one member stays` | `is complete (dungeon` |
|---|---|---|---|---|---|
| `run2-arm2-requeue.log` (§10's run + §11's re-queue) | 0 | 1 | 1 | 0 | 1 (Proposal 3, the run §11 re-queued) |
| `run3-arm3-proposal.log` (§12) | 8 lines = 4 events (the four kept bots) | 0 | 0 | 0 | 1 (Proposal 4) |

§12 is the only arm with a nonzero `Result: 6`, and it is the "member already stands on the run's map"
refusal the code under test answers with `Keeping … in the group`; no party was split and no bot was
parked.
