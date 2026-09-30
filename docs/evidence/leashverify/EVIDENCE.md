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

and the join below was made by clicking (383,495) — the position a 1:1 read of the capture gives
(queuepath's measurement) — **not** the reported centre.

The factor is exactly the ratio between the screen and `UIParent`:

```
report: screen_x = ui_left / UIParent:GetEffectiveScale()      (here GetEffectiveScale() = 1)
        screen_y = (UIParent:GetHeight() - ui_top) / scale     (here = 768 - ui_top)
truth : X(437,229) -> GetCursorPosition() UI(466,524)  =>  screen = ui * (720 / 768) = ui * 0.9375
        341 * 0.9375 = 320   (button left)     517 * 0.9375 = 485   (button top)
        409 * 0.9375 = 383   (reported centre) 528 * 0.9375 = 495   (the verified click point)
```

`UIParent:GetHeight()` is 768 while the window is 1280x720, so the fix's `/scale` divides by 1 where it
must divide by 1.0667 (= 1365.3/1280 = 768/720): every rect it reports is 6.7% too far right and too
far down — 26 px and 33 px at this button, more than the 7 px that cost the humanleash slice its run.
**This is a real defect in the client-tooling fix, reported and not worked around silently**: the
clicks below use the 1:1 positions the client's own `IsMouseOver` confirms.

The report also does not reach the **dungeon rows** at all (`ScenarioQueueFrameSpecificScrollFrame`'s
walk prints 29 nodes, all chrome: the type dropdown, two scroll frames, the role buttons ×3 sets, the
Find Group buttons ×3; and the scroll frame's three children are empty `Frame`s). So "the reported
centre of the dungeon row" cannot be clicked as written either; the rows were clicked at their drawn
1:1 positions, each verified by the next screenshot.

### 2.1 The queue, deterministically — the join

The stale tick of items 256/258 was reproduced and cleared, and the selection made a singleton, all
with real clicks:

* `20260929-234442-44-tick-stockade.png` — `✓ Stormwind Stockade (10-81)` ticked (click at its drawn
  checkbox, (251,340));
* `20260929-234459-46-untick-wailing.png` — the stale `✓ Wailing Caverns (8-81)` cleared (click at
  (251,295)); `Stormwind Stockade` is then the **only** tick;
* `20260929-234528-47-roles.png` — the drawn roles: `GetLFGRoles true,false,true,false`;
* `20260929-234629-50-popup.png` — `Type: Specific Dungeons`, only the Stockade ticked, then `Find
  Group` (clicked at (383,495)) → `Leave Queue` + the ready popup drawing `Stormwind Stockade`,
  `Bosses Defeated: 0/3`.

The server's own record (line numbers of `stacks/leashverify/logs/worldserver/Server.log`):

```
2416| CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 5, Dungeons: 1
2441| Player-1-00000017 joined (player), Members: Conjurus. Dungeons (1): 12
2449| Player-1-0000000C joined (player), Members: Nolen. Dungeons (1): 12
2457| Player-1-0000000B joined (player), Members: Hadrian. Dungeons (1): 12
2852| SMSG_LFG_QUEUE_STATUS [Player: Amelia Player-1-00000002, Account: 1] state: Proposal, dungeon: 12, ..., queuedTime: 7, tanks: 0, healers: 0, dps: 1
```

**One** `CMSG_DF_JOIN`, `Dungeons: 1`, and the selection is **12** (the bots' read-back names it; the
ready popup draws `Stormwind Stockade`). The roles are the character's logged-in `0x05`
(Leader|Healer) — no role button was clicked, exactly as in queuepath's accepted run (`roles: 5`); the
role buttons were used only as a probe of the report's geometry (§2). Nothing named the human in the
old item-227 line (§4).

## 3. Entry and the entry settle (263) — PROVEN

```
2963| Player Amelia is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2964| Player Hadrian is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2965| Player Nolen is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2966| Player Haiden is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
2967| Player Conjurus is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
```

All five (the human + four bots) land on map 34, and the run is driven by the compiled Stockade guide:

```
3241| Bot 'Conjurus': the run's landing point is (66.8, 0.8, -23.0) on map 34 - no fightable creature has it inside its own aggro radius, so holding the party there keeps it out of a fight it did not choose (roadmap item 263)
3242| Bot 'Conjurus': the run's *entry settle* is open - the party holds at its landing point until every live member has landed and woken up (a bot when its session stands on the map, the party's player when she has moved from where she landed); a member that is attacked still fights back. It is bounded by Bot.Dungeon.EntrySettleTimeoutSeconds = 60 as a safety net, not as the normal path
3634| Bot 'Haiden': the run's entry settle is over - 5 of 5 live member(s) are on map 34 and awake, the party's player 'Amelia' having moved 3.5 yd from her landing point; the party may advance now
3635| Bot 'Haiden' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 79 yd to go (0 step(s) of the guide's order followed so far)
```

Between the first teleport (2963) and the release (3634) there is **no** guide walk, **no**
`pull N of the run` and no tank engage:

```
$ grep -c "walks the party"        (log 2960..3300) = 0
$ grep -c "pull [0-9]* of the run" (log 2960..3300) = 0
```

The release names the members' sessions on the map **and** the human's movement — the movement rule,
not the bound; the `EntrySettleTimeoutSeconds` path never fired (`grep -c "entry settle \*safety net\*
is spent" = 0`). The landing pocket is clean (quoted above: no fightable creature has the landing
point in its aggro radius).

## 4. The human leash (261) — the hold, the calls, and the item-227 negative control

The human was parked from the landing on. The leash held the walk (no `walks the party` line between
the settle's open at 3242 and the release at 3634 — the walk never started) and called her at the
cadence, alternating, logged as the leash's own call and not as a guide tip:

```
3561| Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): Follow me, Amelia
3577| Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): This way, Amelia
3588| Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): Follow me, Amelia
3631| Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): This way, Amelia
```

After the release she stood still again while the tank walked off, and the run **held** — the walk in
flight stopped and no pull was ever made:

```
$ grep -c "walks the party"        (whole run) = 6   (all before the hold re-engaged)
$ grep -c "pull [0-9]* of the run" (whole run) = 0
TC> bots dungeon status
| Party-0-000000000001     | dungeon 12    map 34     | puller Haiden         | 5 member(s) | pack -                              | 0 pull(s), 8 kill(s), 0 death(s) |
    guide: Dungeon Guides\Classic Dungeons\The Stormwind Stockade
    step : step 1: objective '-' at (145.5, 0.7), floor 1
```

Eight creatures were killed at the entrance with **0 pulls** — the entrance mobs came to the party and
the tank peeled them off the human (`Tank bot 'Haiden' [native] taunts 'Petty Criminal' (entry 46382)
with spell 355 to peel it from 'Amelia'`), which is the landing pocket's own known problem and not a
pull the run chose.

**The item-227 negative control** (the run's stricter human rule can never name her):

```
$ grep -c "holds the pull for the party.*Amelia"  = 0
$ grep -c "strung out - 'Amelia'"                 = 0
```

The run's live record at teardown (the leash still holding her at the entrance, the run pinned on
guide step 1). The four calls span ~2 minutes rather than the 10 s cadence: at this entrance the tank
repeatedly has to close on the human to peel the entrance mobs off her (`taunts 'Petty Criminal' … to
peel it from 'Amelia'`), and every re-approach drops her back inside `HumanLeashYards = 15`, which
resets the hold — so the wait that ends in a give-up never accumulated in this run (no
`giving up after …` line exists). That is a property of the landing pocket, not a missing rule; the
give-up needs a stretch in which the puller can actually leave her behind.

## 5. Arm hygiene (the rule item 265's slice measured)

```
grep -c "Result: 6"  (whole log) = 0    # no entry refusal: the instance was clean — the template DB
                                        # had lfg_data 0, group_member 0, groups 0, no character on
                                        # map 34 (`SELECT ... FROM characters` before the run)
grep -c "heals '"    (whole log) = 0
```

No reset was needed inside the stack: the arm used a **fresh stack** whose DB template carried no LFG
or group state and no member on map 34 (measured before the queue, quoted above).

## 6. What is NOT proven in this window (stated, not implied)

* **261 B (walk her back into the leash → the walk and pulls resume and the calls stop)** — not
  reached: driving the parked client back up to the tank needed a sustained movement the
  click/keydown path could not deliver reliably in the budget (one click at the world did nothing;
  the `w` hold worked once, for the settle release);
* **261 C/D (the 180 s announcement, the movement-voided grace, a grace that passes → the run leaves;
  and the second-instance case `.bots teleport`)** — not reached: the run was still live in its hold
  when the budget ran out. `grep -c "giving up\|stood down on its human leash\|left the dungeon run"`
  = 0: **no** give-up line exists in this run's log;
* therefore also **not** observed: the run's own exit path driven by the leash.

Everything in §1–§5 is measured; the client-side positions in §2 are the client's own answers
(`IsMouseOver`, the drawn checkboxes), not derived tables.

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
   (measured twice; the same trap queuepath recorded, whose fix is manual). `./client.sh <slice> type`
   does not do it — worth adding to the driver.
2. **The chat input cap is ~255 characters** even after `ChatFrame1EditBox:SetMaxLetters(4000)`: a
   210-character `/run` chunk executes, a ~285-character one does not (truncated → syntax error →
   prints nothing). Long `/run` probes have to be split across calls.
3. **`Escape` closes the Dungeon Finder** (it was needed once to unstick a chat box): everything has to
   be re-opened and re-scrolled; the Specific-dungeon list's *scroll position* is not restored from
   the client's saved state, the *type* selection is.
4. The LFG **type dropdown's rows are hit ~12 px below where their text is drawn** (`Specific
   Dungeons`' drawn text at y≈265 does nothing; y≈277 selects it), while the **dungeon-list rows and
   the Find Group button are hit exactly where they are drawn** (1:1). Two different offsets in the
   same frame tree — never derive one from the other.
5. `/wth queue`'s own report cannot be read from the chat in one shot; the slice read it
   by appending the captured lines to `WowTestHarness.BuildDocument(...).notes` and reloading (the
   SavedVariables are only flushed on `PLAYER_LOGOUT`, which also overwrites any hand-written
   `WowTestHarnessDB` — the notes route survives that, a hand-written DB does not).

## 9. Artefacts (kept by `wow_stack op=rm`)

`stacks/leashverify/client-evidence/`: the gate/queue/entry screenshots quoted above
(`20260929-232456-01-in-world.png` … `20260929-234629-50-popup.png`), the mouse-over and row probes,
and the teardown state.
`stacks/leashverify-logs-<stamp>/worldserver/Server.log`: the whole run.
