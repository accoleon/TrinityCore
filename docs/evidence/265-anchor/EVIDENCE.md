# anchor265 — roadmap item 265: a crowned bot leader inside an LFG dungeon holds position

Slice `anchor265`, branch `slice/anchor265`, worktree `stacks/anchor265/tree`, based on `bots`
`0b45b463fb`. Server-side only (no client). Fix commit **`ca0f56e67c`** (`LFGMgr.cpp`, +21/-1); the
binary that produced the after-fix window was `/usr/local/bin/worldserver` md5
`95579641652b863b6d4fc9099a38e6fe` = `stacks/anchor265/deploy/worldserver`, banner
`TrinityCore rev. 0b45b463fb42+ … (slice/anchor265 branch)`.

**Headline: the item's stated cause is refuted by measurement, and the fix is not in `BotAI.cpp`.**
The stranded member's `BotDungeonMgr::IsDrivingRun` **is** true and `GetMarchAnchor` **does** return the
party's tank; what it is denied is the *map*: a bot-only LFG run re-forming while part of the party
still stands in the instance it never left **splits the party across two instances of the same map**,
`BotAI::ResolvePartyAnchor`'s `anchor->GetMap() != me->GetMap()` drops the cross-instance anchor, and
the member holds position. The fix is one line in `LFGMgr::TeleportPlayer`: teleport the joining member
into the instance of the party member it is already being sent *to*.

## 1. Scenario (fixtures and slice-local tuning, declared)

Roster (`characters` / `character_bot_roster`; template characters plus one created like wipewhy's
run-B healer): `Nolen` monk 20 (tank), `Dallin` rogue 11, `Dyrius` warrior 18, `Quiver` hunter 18, and
**`Flannan`** — shaman 17, `.bots create Flannan 11 7 0` + `characters.level = 17` — the only member
**without an instance lock for map 34**.

`stacks/anchor265/configs/worldserver.conf` (slice-local, git-ignored):

```
Bot.AutoLogin.Min = 5   Bot.AutoLogin.Max = 5     Bot.Dungeon.QueueWithoutPlayer = 1
Bot.Dungeon.DungeonId = 12 (Stormwind Stockade, map 34)      Bot.ChromieTime.Expansion = "cata"
Bot.Dungeon.StuckSeconds = 60 -> 900        # the four log in inside the instance; keep them there
```

Run-B shape, as wipewhy produced it: a **first** LFG run seats all five in one instance (`Result: 0`
for all five, §2.2); `saveall`; then a fresh process whose four bots log in *inside* their instance
while `Flannan` logs in outside, and the finder re-forms the group. `.bots chromietime <bot> cata` for
every member at every boot (the era trap).

## 2. Baseline — the defect reproduces exactly (stock binary)

```
2204:Player Nolen was refused the teleport into dungeon 12 (map 34): it is on map 34 at (66.8395, 0.820416, -22.9799), teleport state 0, in world true. Result: 6.
2206:Player Nolen is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 6
        … Dallin, Dyrius, Quiver identical (`Result: 6`)
2219:Player Flannan is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2261:Bot 'Flannan' is inside instance map 34 with nobody to follow (it leads the group itself and the party holds no real player); holding position, its guide route stays frozen
2272:Bot 'Flannan' heals nothing: nobody in the party is below its band (rotation spell 61295, band 85%)
2468:Bot 'Dallin' wipe detection: 3 of 5 member(s) are dead on map 34, encounter=0 (Bot.Dungeon.WipeDeaths = 3) - the run holds the pull and the party re-forms at the run's entrance (wipe 1 of the run)
$ grep -c "heals '" <that window>   ->  0
```

That is item 262's run B: four `Result: 6` (refused because they are already on the map, and *kept*),
one `Result: 0` — **the crowned leader** (`it leads the group itself`) and the healer — zero heal casts,
`wipe 1` at 3 of 5 dead.

### 2.1 The mechanism, from the same window (the item's premise does not hold)

`BotAI::ResolveFollowTarget`'s dungeon branch is
`if (sBotDungeonMgr->IsDrivingRun(me)) return sBotDungeonMgr->GetMarchAnchor(me);` and the fallback
below it excludes the group leader — but **`IsDrivingRun` was true for the stranded bot**, proven by a
line only its own `BotDungeonMgr::UpdateBot` tick can write (`UpdateBot` returns early unless
`IsDrivingRun(bot)`):

```
2557:Bot 'Flannan': the wipe of the run of group Party-0-000000000001 is over after 31 s - nobody is dead on map 34 any more and the party is back at its entrance (within 10 yd); 1 wipe(s) of the run so far
```

`IsDrivingRun(Flannan)` true ⇒ `GetMarchAnchor(Flannan)` ran ⇒ `ResolvePuller(Flannan)` returned the
tank (`Nolen`: alive, same `MapId`, `BotLfgMgr::IsPartyTank` true — the same call that answers `Nolen`
for the others). The only remaining way for `ResolvePartyAnchor` to answer *nobody* is its own map
check:

```cpp
Player* const anchor = ResolveFollowTarget();
if (!anchor || anchor->GetMap() != me->GetMap())   // BotAI.cpp:456-458
    return nullptr;
```

so the tank is on **another `Map` object of map 34** — a second instance. From the outside: the four
refused members stand on map 34 in the instance they never left
(`LFGMgr::TeleportPlayer`'s "already on the run's map" refusal compares only `(MapId, difficulty)`, and
that refusal keeps them), while the newcomer's worldport went through `MapManager::CreateMap`, which
finds no recent instance for the freshly-created group and therefore **generates a new instance id**
for map 34. The run's own bookkeeping cannot see the split at all — it compares `MapId`s:

```
2268:Bot 'Nolen': the run's party is gathered - 5 of 5 member(s) within 30 yd (map 34, pack none)
```

### 2.2 The control (same slice, clean shape: all five `Result: 0`)

With every member actually teleported (`Result: 0` for all five) there is one instance and the crowned
leader follows; the instrumented probe build logged, for the crowned leader of that run:

```
PROBE265 'Dyrius': mapid=34 diff=1 group=Party-0-000000000001 leader=Player-1-000000001C realLeader=0 inLfgDungeonMap=1 lfState=5 lfgGroup=Party-0-000000000001 lfgDungeon=12 drivingRun=1 marchAnchor='Hadrian' anchorMapSame=1
Bot 'Dyrius' is inside instance map 34; following 'Hadrian' (the party's real player; guide route held)
Bot 'Nolen' heals 'Hadrian' with rotation spell 115151 (band 95%; it is the party's tank; 1 member(s) below the band; 'Hadrian' at 47%)
```

`drivingRun=1 … anchorMapSame=1` for a crowned bot leader: the crown never blocked the branch. (The
probe was temporary instrumentation; the commit has no `BotAI.cpp` change.)

## 3. The change

`src/server/game/DungeonFinding/LFGMgr.cpp`, `LFGMgr::TeleportPlayer` — the only file touched:

```cpp
         float orientation = dungeon->o;
+        // The instance the destination lies in, when a member already inside one
+        // named the position (see the loop below) …
+        Optional<uint32> instanceId;
 
         if (!fromOpcode)
         {
             // Select a player inside to be teleported to
             …
                 if (plrg != player && plrg->GetMapId() == uint32(dungeon->map))
                 {
                     …
                     orientation = plrg->GetOrientation();
+                    instanceId = plrg->GetInstanceId();
                     break;
                 }
             }
         }
         …
-        if (!player->TeleportTo({ .Location = WorldLocation(mapid, x, y, z, orientation), .LfgDungeonsId = dungeon->id }))
+        if (!player->TeleportTo({ .Location = WorldLocation(mapid, x, y, z, orientation), .InstanceId = instanceId, .LfgDungeonsId = dungeon->id }))
```

`Player::TeleportTo` already carries `Optional<uint32> InstanceId` (`Player.h:1291`), and the worldport
resolves the destination with `sMapMgr->FindMap(mapId, *loc.InstanceId)` when it is set — so the joiner
lands in the instance the member it is sent to stands in, instead of minting a second one. The
instance-less path (nobody inside yet) is unchanged: the first member still creates the group's
instance and the rest find it through `group->GetRecentInstanceId`.

**Deliberately not changed:** `BotAI.cpp` (not one line — the human-first branch, the `IsDrivingRun`
branch, the leader fallback and the map check are all correct as they stand; only the *log*'s
`it leads the group itself` why-string misattributes this failure to the crown) and
`BotDungeonMgr.cpp` (another slice's file). The `Result: 6` refusal for a member already on the map is
left alone: it is what keeps the four where the party is, and it is correct once the newcomer joins them.

## 4. After the fix

Fix binary verified in the container (`/usr/local/bin/worldserver` md5 `95579641652b863b6d4fc9099a38e6fe`
= `stacks/anchor265/deploy/worldserver`); a re-formed bot-only Stockade run whose crowned leader
(`Flannan`, the run's group leader — the member that held position in §2):

```
1928:BotAI: 'Flannan' starts following 'Nolen' (distance 2)
1929:BotAI: 'Flannan' follows in slot 3/4 (chase angle 3.93 rad, tolerance 0.026)
1930:Bot 'Flannan' is inside instance map 34; following 'Nolen' (the party's real player; guide route held)
1932:Bot 'Flannan' heals 'Quiver' with rotation spell 61295 (band 85%; it is the lowest-health member; 1 member(s) below the band; 'Quiver' at 100%)
2033:Bot 'Flannan' heals 'Nolen' with rotation spell 61295 (band 85%; it is the party's tank; 1 member(s) below the band; 'Nolen' at 100%)
2196:Bot 'Flannan' heals 'Nolen' with rotation spell 61295 (band 85%; it is the party's tank; 2 member(s) below the band; 'Nolen' at 68%)
2250:Bot 'Flannan' heals 'Dyrius' with rotation spell 8004 (band 60%; it is the lowest-health member; 1 member(s) below the band; 'Dyrius' at 53%)
1454:Bot 'Nolen': the run's party is gathered - 5 of 5 member(s) within 30 yd (map 34, pack none)
2034:Bot 'Nolen': the run's party is strung out - 'Flannan' is 30 yd back, 4 of 5 member(s) within 30 yd (map 34)
3719:Bot 'Dyrius' killed 'Randolph Moloch' (entry 46383) in the dungeon run - kill 31 of the run
3987:Bot 'Nolen' walks the party to guide step 4 ('Lord Overheat', kill floor 1) at (99.6, -116.5) - 38 yd to go (11 step(s) of the guide's order followed so far)
```

| | baseline (§2, stock) | after the fix |
|---|---|---|
| crowned leader | `nobody to follow … holding position` | `following 'Nolen'` — no such line |
| distance to the party | 68 yd (outside `Bot.Heal.Range = 30`) | 30 yd; `gathered - 5 of 5` |
| healer's `heals '<member>' with rotation spell …` | **0** | **8** |
| reach | entrance blob only | kill 31 = **Randolph Moloch**, walking to `Lord Overheat` |
| counters | 4 deaths, `wipe 1` at 3 of 5 | 39 kills, 2 deaths, **no wipe** |
| assertions / `RestartCount` / `Missing name` | none | none (`RestartCount` 0, `grep -c 'Missing name'` 0) |

**Stated plainly — the one gap in this arm.** The §4 window is a boot in which the run was *restored*
from the `characters` rows with all five members already inside the instance: it proves the state
(crowned leader following, healer healing, party together, boss reached) but not by itself the teleport
path. The controlled post-fix split run (four inside + the fresh healer outside) was started after it —
the process was restarted without recreating the container, the LFG rows were dropped while it was down
(`docker stop` → `DELETE FROM lfg_data / groups / group_member` → `docker start`), its window is
`postfix-4member-run-server.log` — but in that boot the finder seated the four as a 4-member group and
left `Flannan` queued as Healer behind them, and the run wiped at 3 of 4 dead before the healer was
seated. So the split-shape acceptance run **after** the fix was not completed; reproduce with §1 and a
fifth member that is outside when the group re-forms.

**Raw windows.** `postfix-4member-run-server.log` (committed here) is the after-fix 4-member boot kept
by the teardown. The baseline window (§2) was copied out of the slice during the run but lived in
`stacks/anchor265/evidence-265/`, which `stack.sh rm` deletes; its lines are quoted above as read, and a
re-run reproduces them with §1 (the defect is in the unpatched code, so `git stash`-ing the commit and
re-running §1 reproduces the baseline exactly).

## 5. Arm (B) — the human-anchored path

**Not re-run**: this slice has no client (`op=new` without `--with-client`) and the 50-minute cap was
reached, so this is the code-path argument plus item 256's recorded demo — stated plainly.

* The change is purely additive inside the `if (player->GetMapId() != uint32(dungeon->map))` branch of
  `LFGMgr::TeleportPlayer`; the follow layer is untouched, so `BotAI::ResolveFollowTarget`'s order is
  exactly item 256's — (1) a real-player group leader, (2) any real player in the party, (3) the run's
  march anchor, (4) the bot leader — the human branches stay first.
* Reference behaviour from `stacks/ameliawatch-logs-20260929-222238/client-evidence/`
  (`final-server.log`, `Server-run2-window.log`, `run3-server.log`):

```
Bot 'Dallin' is inside instance map 34; following 'Amelia' (the group leader; guide route held)
Bot 'Flannan' is inside instance map 34; following 'Amelia' (the group leader; guide route held)
Bot 'Nolen' is inside instance map 34; following 'Amelia' (the group leader; guide route held)
Bot 'Quiver' is inside instance map 34; following 'Amelia' (the group leader; guide route held)
BotAI: 'Dallin' starts following 'Amelia' (distance 2)
BotAI: 'Flannan' starts following 'Amelia' (distance 2)
BotAI: 'Nolen' starts following 'Amelia' (distance 2)
BotAI: 'Quiver' starts following 'Amelia' (distance 2)
     25 Bot 'Quiver' assists 'Nolen': attacking 'Petty Criminal' (entry 46382) - the party tank's victim
     25 Bot 'Flannan' assists 'Nolen': attacking 'Petty Criminal' (entry 46382) - the party tank's victim
     25 Bot 'Dallin' assists 'Nolen': attacking 'Petty Criminal' (entry 46382) - the party tank's victim
```

and the teleport change cannot reach that configuration except by putting the joiner in *her* instance
instead of a second one — which is the same-member-position path it already used, and what that shape
wants (`docs/third-party-cores/voidspark-findings.md:275`: *"While the human stays, bots stay: follow,
fight, and keep advancing"*).
