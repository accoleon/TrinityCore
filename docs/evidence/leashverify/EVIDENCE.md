# EVIDENCE — slice `leashverify`: the human leash (261) and the entry settle (263), live

The code under test is branch `slice/humanleash` (`36b79cd5fc` the code, `9c631d1bc6` its write-up). Its
own EVIDENCE.md (`docs/evidence/humanleash/`) states plainly that its live acceptance was never
reached, because the Dungeon Finder never submitted a join. This slice finishes that run.

`stack.sh new` refuses a branch that already exists (`git show-ref --verify refs/heads/$branch`), so
the slice is a **new branch cut from the humanleash tip** with the same tree:

```
./stack.sh new leashverify --bots 4 --max 12 --with-client --branch slice/leashverify --from slice/humanleash
  worktree : /home/accoleon/wowmidnight/stacks/leashverify/tree (slice/leashverify @ 9c631d1bc6)
```

`slice/humanleash`'s commits are untouched (no rebase, no commit on that branch).

## 0. Build / deploy / boot

```
binary   : TrinityCore rev. 9c631d1bc6d9 2026-09-29 22:53:16 -0700 (slice/leashverify branch)
RestartCount=0 Status=running
grep -ac 'Missing name' logs/worldserver/Server.log = 0
docker exec ... grep -ac 'entry settle'  /usr/local/bin/worldserver = 1
docker exec ... grep -ac 'the human leash' /usr/local/bin/worldserver = 1
grep -a -o "the run's entry settle is over[^\"]\{0,60\}" /usr/local/bin/worldserver
  the run's entry settle is over - {} of {} live member(s) are on map {} and awake{}; the pa
```

The deployed binary carries the new code (the rev banner alone cannot show it).

**Declared slice-local conf tuning** (`stacks/leashverify/configs/worldserver.conf`, applied with
`reload config`; the keys are read live through `sConfigMgr` on the hot path):

| key | value | why |
|---|---|---|
| `Bot.Dungeon.HumanLeashYards/WaitSeconds/GraceSeconds/CallSeconds` | `15 / 180 / 30 / 10` | the code defaults (the five keys' documentation is in `worldserver.conf.dist`) |
| `Bot.Dungeon.EntrySettleTimeoutSeconds` | `60` | the code default (the safety net — it did **not** fire, §3) |
| `Bot.Dungeon.WipeRecoverySeconds` 90→**300**, `WipeMaxRecoveries` 2→**8** | | items 256/257's fixture tuning: the scenario must not be ended by the wipe policy |
| `Bot.Dungeon.MaxLevelDelta` 3→**12** | | the template's roster has no healer under level 30; the 5-man could not form otherwise |
| `Bot.AutoLogin.Max = 12` | | so the low-level pool (Nolen 20, Hadrian 28, Conjurus 15, Haiden 21) is online |

## 1. The geometry gate (client tooling fix A) — PASS

`./client.sh leashverify geometry` with **no `--force`**:

```
window   : 1280x705 at 0,0  floating=''  decorations=False
screen   : 1280x720 (compositor output / X screen)
ok width_is_expected / FAIL size_is_expected / ok origin_is_0_0 / ok undecorated_measured
skew     : [0, 0]  ->  verdict : exact - captures and absolute clicks are trustworthy
```

The raw probe (inside the container) reports the crop the fix exists to accept:

```
{"found": true, "exact": true, "crop_bottom": 15, "expected": "1280x720", "decoration_skew": [0, 0],
 "checks": {"width_is_expected": true, "size_is_expected": false, "origin_is_0_0": true, ...}}
rc=0
```

`shot` and `read` then run with no `--force`:

```
geometry : undecorated and exactly 1280x720 at 0,0 - coordinates are exact
.../20260929-232456-01-in-world.png  (1280x705 1.06928MB)
geometry : undecorated and exactly 1280x720 at 0,0 - coordinates are exact
captured
```

`python3 tools/client-testing/window-probe.py --selftest` → `selftest: ok` (rc=0).

## 2. `/wth queue 12` (client tooling fix B) — the report runs, **but its screen conversion is wrong**

Installed with `./client.sh leashverify addon install`; run as
`/run SlashCmdList["WOWTESTHARNESS"]("queue 12")` (the harness's own `/wth` slash does not reach this
client's dispatch — queuepath measured that; `/run SlashCmdList[...]` does). The report is 159 lines;
its Find Group line, verbatim:

```
queue: ScenarioQueueFrameFindGroupButton -> ScenarioQueueFrameFindGroupButton [Button] text="Find Group"
  checked= enabled=true shown=true screen=341,517-476,539  centre=409,528
LFDQueueFrameRoleButtonDPS [Button] text="" ... screen=433,162-481,210  centre=457,186
```

**The reported centre is not on the button.** Measured with the client itself as the oracle (move the
X pointer, then ask the frame):

```
X pointer (409,528) -> ScenarioQueueFrameFindGroupButton:IsMouseOver() = false
X pointer (383,495) -> ScenarioQueueFrameFindGroupButton:IsMouseOver() = true
```


The factor is exactly the ratio between the screen and `UIParent`:

```
report: screen_x = ui_left / UIParent:GetEffectiveScale()      (here GetEffectiveScale() = 1)
        screen_y = (UIParent:GetHeight() - ui_top) / scale     (here = 768 - ui_top)
truth : X(437,229) -> GetCursorPosition() UI(466,524)  =>  screen = ui * (720 / 768) = ui * 0.9375
        341 * 0.9375 = 320   (button left)     517 * 0.9375 = 485   (button top)
        409 * 0.9375 = 383   (reported centre) 528 * 0.9375 = 495   (the verified click point)
```

`UIParent:GetHeight()` is 768 while the window is 1280x720, so the fix's `/scale` divides by 1 where it

The report also does not reach the **dungeon rows** at all (`ScenarioQueueFrameSpecificScrollFrame`'s

### 2.1 The queue, deterministically — the join


* `20260929-234459-46-untick-wailing.png` — the stale `✓ Wailing Caverns (8-81)` cleared (click at
  (251,295)); `Stormwind Stockade` is then the **only** tick;


```
2416| CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 5, Dungeons: 1
2441| Player-1-00000017 joined (player), Members: Conjurus. Dungeons (1): 12
2449| Player-1-0000000C joined (player), Members: Nolen. Dungeons (1): 12
2457| Player-1-0000000B joined (player), Members: Hadrian. Dungeons (1): 12
2852| SMSG_LFG_QUEUE_STATUS [Player: Amelia Player-1-00000002, Account: 1] state: Proposal, dungeon: 12, ..., queuedTime: 7, tanks: 0, healers: 0, dps: 1
```

**One** `CMSG_DF_JOIN`, `Dungeons: 1`, and the selection is **12** (the bots' read-back names it; the


```
2963| Player Amelia is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2964| Player Hadrian is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2965| Player Nolen is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2966| Player Haiden is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2967| Player Conjurus is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
```


```
3241| Bot 'Conjurus': the run's landing point is (66.8, 0.8, -23.0) on map 34 - no fightable creature has it inside its own aggro radius, so holding the party there keeps it out of a fight it did not choose (roadmap item 263)
3242| Bot 'Conjurus': the run's *entry settle* is open - the party holds at its landing point until every live member has landed and woken up (a bot when its session stands on the map, the party's player when she has moved from where she landed); a member that is attacked still fights back. It is bounded by Bot.Dungeon.EntrySettleTimeoutSeconds = 60 as a safety net, not as the normal path
```


```
$ grep -c "walks the party"        (log 2960..3300) = 0
$ grep -c "pull [0-9]* of the run" (log 2960..3300) = 0
```




```
3561| Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): Follow me, Amelia
3577| Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): This way, Amelia
3588| Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): Follow me, Amelia
```


```
```





## 7. What the leash cannot see (from the code, re-stated as still true)

* **line of sight**: the measure is `bot->GetDistance(member)`, so a player behind a wall within 15 yd
  counts as following, and a visible player 30 yd away does not;
* **a dead human**: a corpse on the map is measured like any other member — a dead player 40 yd back
  holds the run exactly like a live one (unlike the item-227 rule, which has a corpse carve-out for
  *bots*); only her **map** is checked, never `IsAlive`;
* **a human on another map** (still loading, or having left the instance): `member->GetMapId() ==
  run.MapId` excludes her entirely, so the leash does not apply at all — the *entry settle* is what
  waits for her to land, and only once she is on the map does her case silence it;
* **movement on the z-axis**: the awareness and grace yardsticks use x/y only, so a fall or a lift is
  not a move;
* **a human who is porting/relogging**: `MeasureEntrySettle` skips a member with no session (the party
  is not held for somebody who cannot be moved).

## 8. Client traps measured on the way (worth knowing upstream)

1. **The X input focus can be lost silently** while the client keeps rendering: `xdotool type` then
   goes nowhere (`/run` markers stopped appearing) while **clicks keep working**. Restored with
   `xdotool search --name "World of Warcraft" | tail -1 | xargs -I{} xdotool windowfocus {}`
4. The LFG **type dropdown's rows are hit ~12 px below where their text is drawn** (`Specific
   the Find Group button are hit exactly where they are drawn** (1:1). Two different offsets in the
   same frame tree — never derive one from the other.
