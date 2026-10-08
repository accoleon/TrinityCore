# Deadmines (map 36) - take 2: right-click click-to-move found, two runs, both ended by the human leash

Slice **`deadmines-30b`**, branch `slice/deadmines-30b` (from `slice/deadmines-run30`), 4 bots + the
headless client. Entry point: `wow_stack op=new slice=deadmines-30b from=slice/deadmines-run30 bots=4
withClient=true launch=true`. All times are host wall clock (`-07:00`), and every `client-evidence/*`
file name carries the clock.

## 0. The click-to-move finding (the point of this take)

**Mechanism that works: a RIGHT-click (`button 273`) on terrain, with the client's `autoInteract`
CVar on.** Measured on our own client, DB as the position oracle (the only one - see below):

| # | action | before (DB) | after (DB) | delta |
|---|---|---|---|---|
| 1 | `SetCVar("autoInteract","1")` (was `0`), then **left**-click 640,400 | 66.8395, 0.820416, -23.0632 | 66.8395, 0.820416, -23.0632 | **0 yd** |
| 2 | left-click 900,520 | same | same | **0 yd** |
| 3 | left-click 640,430 (after a `/logout` + re-enter, CVar still 1) | same | same | **0 yd** |
| 4 | **right**-click 640,300 | -13.6277, -378.198, 60.8385 | -14.345, -374.257, 60.9958 | **4.0 yd** |

* `GetCVar("autoInteract")` read `0` at first and `1` after `/run SetCVar("autoInteract","1")`, and it
  stayed `1` across a `/logout` back to the character list and a re-enter. `GetCVar("clickToMove")` was
  already `1` and is not the switch.
* The Options UI path (orchestrator, and consistent with our panel): **Options -> Controls**, no tabs -
  the "Mouse" *subsection header* inside the Controls page (below the Movement/Combat rows), with the
  **"Click-to-Move"** checkbox under it. We could screenshot the Controls page and its Mouse section
  (`opts2.jpg`), but not the Click-to-Move row itself: the panel's row list needs scrolling to reach it
  and the WowTestHarness overlay covers the panel's top. The checkbox is the UI for the `autoInteract`
  CVar we set from script.
* **This 12.1 client makes unit values secret to insecure Lua**: the harness state bar
  (`./client.sh read`, checksum ok, 24 fields) carried `health_max`, `power_max`, `aura_count`,
  `bag_free`, `bag_items`, `lfg_state`, `lfg_role_queued`, `lfg_role_drawn` - but **not** `health`,
  `power`, `x`, `y`, `z` or `facing`. The addon oracle therefore cannot report a position; every
  position in this file comes from `.saveall` + `characters.position_*`.
* Follow-up honesty: after the second run rolled the party out, the owner was **dead at a spirit
  healer with a modal "Resurrect Now?" popup**, and three further right-clicks (14:53:00, 14:54:19)
  moved her **0 yd** (placeholder position unchanged): a modal popup captures the pointer, and neither
  the pointer click at the dialog's `Resurrect` button (592,234/592,236) nor `key Return` dismissed it.
  The right-click move is therefore proven once (#4) and the take-2 window ended with the owner
  unable to be driven - it was never led through the instance.

## 1. Setup (same as run30)

```
.pdump copy Amelia 1 Ownertirty          # "Character loaded successfully!"   (guid 42, account 1)
.character level Ownertirty 20           # "You changed level of Ownertirty to 20."
.bots logout Levelbot                    # park the surplus 3rd warrior; Hadrian (holy) logs in
.character level Trailbot 20 ; .character level Furybot 20
.character level Everard 20  ; .character level Hadrian 20
```
Bot pool at queue time: `Bot pool: active, 22 enabled of 35 rostered, 4 online` -
`| Trailbot | protection |` tank, `| Furybot | fury |` dps, `| Everard | frost |` dps,
`| Hadrian | holy |` healer; owner = dps. The client entered world as **Ownertirty** (level 20 paladin).

## 2. Queue - the real click path, twice

`key i` then pointer clicks (same coordinates as run30, re-measured on this client):

| # | action | coordinate | evidence |
|---|---|---|---|
| 1 | open the Finder | `key i` | `20261004-142939-q-finder.png` |
| 2 | Type dropdown | `click 521 232` | |
| 3 | "Specific Dungeons" | `click 390 277` | |
| 4 | scroll to Classic | `/run LFDQueueFrame.Specific.ScrollBox:SetScrollPercentage(0.55)` | |
| 5 | tick Deadmines | `click 259 319` | `20261004-142948-q-rows.png` |
| 6 | untick Gnomeregan | `click 259 397` | (same shot) |
| 7 | **Find Group** | `click 388 499` | `20261004-142959-q-proposal.png` |
| 8 | ready dialog **Enter** | `click 575 300` | `20261004-143022-q-accept.png` |

```
CMSG_DF_JOIN [Player: Ownertirty Player-1-0000002A, Account: 1] roles: 8, Dungeons: 1
Player-1-0000002A joined (player), Members: Ownertirty. Dungeons (1): 6
Player-1-00000006 joined (player), Members: Trailbot.  Dungeons (1): 6
Player-1-0000000B joined (player), Members: Hadrian.   Dungeons (1): 6
Player-1-0000000A joined (player), Members: Everard.   Dungeons (1): 6
Player-1-00000007 joined (player), Members: Furybot.   Dungeons (1): 6
CMSG_LFG_PROPOSAL_RESULT [Player: Ownertirty Player-1-0000002A, Account: 1] proposal: 2 accept: 1
Proposal 2 is complete (dungeon 6): 5 member(s) accepted, the group is made.
```
`Dungeons (1): 6` = Deadmines, map 36, normal. The **second** queue (re-run) repeats the same path:
`key i` -> `click 388 499` (Find Group, the selection is remembered) -> `click 575 300` (Enter), and the
harness oracle confirms `GetLFGMode(1) proposal/unaccepted` -> accepted, 5 members.

## 3. Timings and the two terminal states

| | run 1 | run 2 |
|---|---|---|
| teleported into map 36 | `Player ... teleported in to map 36 (x: -14.5732, y: -385.475, z: 62.4561) Result: 0` x5, ~**14:30:25** | same x5, ~**14:35:55** (Everard `Result: 6`) |
| terminal state | **stood down on its human leash** | **stood down on its human leash** (after a wipe) |
| framework summary | `instance run: 0 pull(s), 0 death(s) - group Party-0-000000000001 on LFG dungeon 6 map 36, 210 s, 2 creature(s) killed (the group is gone)` | `instance run: 0 pull(s), 5 death(s) - group Party-0-000000000002 on LFG dungeon 6 map 36, 394 s, 7 creature(s) killed (the group is gone)` |
| elapsed in map 36 | **210 s (3 min 30 s)** | **394 s (6 min 34 s)** |
| vs the 30-minute cap | **not reached** | **not reached** |

**The 30-minute cap was never exercised: both runs died on the leash first.** The stand-down text
(verbatim, run 1):

```
LFGScripts::OnRemoveMember [Party-0-000000000001]: remove [Player-1-0000002A] Method: 0 Kicker: [0000000000000000] Reason: the run stood down on its human leash: 'Ownertirty' stayed more than Bot.Dungeon.HumanLeashYards = 15 yd behind the puller (she was 1 yd back when the grace ended) for 210 s and did not move at all during the 30 s grace that followed the announcement (Bot.Dungeon.HumanLeashWaitSeconds = 180, HumanLeashGraceSeconds = 30)
```
and the run-level line: `Bot 'Trailbot': the run stood down on its human leash: ... - its 5 member(s)
leave the finder group and are sent out of instance map 36`, then
`Bot 'Everard' left the dungeon run Party-0-000000000001 (...) without the deserter: deserter aura no
-> removed, random-dungeon cooldown no -> removed`.

Run 2 got further because the owner was **moved** (held `W`/`S` via `keyinject -d 500 key k:17/k:31`
and right-clicks) so the entry settle saw her move and the run walked:
```
Bot 'Trailbot': the run's *entry settle* is open - the party holds at its landing point until every live member has landed and woken up (... the party's player when she has moved from where she landed)
Bot 'Trailbot' holds the run at its landing point (-14.6, -385.5) on map 36: waiting for 'Ownertirty' to land on map 36 (4 of 5 live member(s) here) - it walks and pulls nothing until the party has landed and woken up (Bot.Dungeon.EntrySettleTimeoutSeconds = 60)
Bot 'Trailbot': the run's entry settle *safety net* is spent after 60 s - it was still waiting for 'Everard' to land on map 36 (4 of 5 live member(s) on map 36) - the run proceeds without it
Bot 'Trailbot' walks the party to guide step 2 ('objective', objective floor 1) at (-187.6, -427.5) - 179 yd to go (2 step(s) of the guide's order followed so far)
```
then, with the owner still and 15 yd+ behind, the follow layer anchored on her again (the item-261
state, hundreds of lines): `BotAI: 'Trailbot' starts following 'Ownertirty' (distance 2)` /
`Bot 'Trailbot' follows in slot 3/4 (chase angle 3.93 rad, tolerance 0.026)`, and the party wiped:
`Bot 'Trailbot' has died` / `Hadrian` / `Furybot` (chat) with the owner dying last
(`death 5 of the run`). `.bots dungeon status` at 14:45 still read
`| Party-0-000000000002 | dungeon 6 | map 36 | puller Trailbot | 4 member(s) | pack - | 0 pull(s), 7 kill(s), 5 death(s) |`,
`guide: Dungeon Guides\Classic Dungeons\Deadmines`, `step : step 2: objective '-' at (-187.6, -427.5)`.
By 14:52:45 all five were back on map 0 and `.bots dungeon status` said
`Instance runs driven by Bot.Dungeon.Goal.Enabled = 1: 0`.

**Fill defect (not fixed mid-run):** `Player Everard is being teleported in to map 36 (...) Result: 6`
and `SMSG_LFG_TELEPORT_DENIED [Player: Everard ...] reason: 6` /
`Keeping Everard in the group of dungeon 6: it already stands on the run's map 0 (false) and/or its
teleport was still in flight (true)` - Everard never entered; both runs ran **4 members on map 36**.
Everard also stayed LFG-locked to dungeon 6 across run 1's roll-out until
`Bot 'Everard' left the finder (its stale dungeon claim was cleared)`.

## 4. Five metric classes (verbatim)

### 4.1 Outcome / timings
The two `instance run:` lines in section 3, plus the counts above: run 2 = 0 pulls, 7 kills, 5 deaths,
394 s. No boss was reached; the guide was still on step 2 out of its route in both runs.

### 4.2 Cast + target spell ids
```
Bot 'Trailbot' rotation cast verified: spell 228920 landed on 'Shattered Hand Assassin' (hp 4685 -> 1423); site BotRotationMgr.cpp:4368
Bot 'Trailbot' rotation cast verified: spell 435222 landed on 'Shattered Hand Assassin' (hp 5249 -> 1407); site BotRotationMgr.cpp:4368
Bot 'Hadrian' rotation cast verified: spell 275773 landed on 'Shattered Hand Assassin' (hp 6667 -> 1407); site BotRotationMgr.cpp:4368
Bot 'Everard' rotation cast verified: spell 205021 landed on 'Shattered Hand Assassin' (hp 13137 -> 12642, aura applied); site BotRotationMgr.cpp:4368
Bot 'Hadrian' rotation cast verified: spell 200652 landed on 'Hadrian' (hp 4315 -> 4315, aura applied); site BotRotationMgr.cpp:4368
Bot 'Hadrian' rotation cast verified: spell 216331 landed on 'Hadrian' (hp 4315 -> 4315, aura applied); site BotRotationMgr.cpp:4368
Bot 'Trailbot' rotation cast verified: spell 6673 landed on 'Trailbot' (hp 6570 -> 6570, aura applied); site BotRotationMgr.cpp:4368
Bot 'Furybot' rotation cast verified: spell 107574 landed on 'Furybot' (hp 4465 -> 4465, aura applied); site BotRotationMgr.cpp:4368
Bot 'Furybot' rotation cast verification FAILED: spell 23881 did NOT land on 'Shattered Hand Assassin' - the core applied nothing measurable (no health change and no aura) (hp 8526 -> 8526, no aura); site BotRotationMgr.cpp:4368
Bot 'Trailbot' [native] closed on 'Shattered Hand Assassin' (entry 46890): out of melee for 0.3 s of this fight's 0.3 s
```

### 4.3 Movement / follow / teleport
```
Bot 'Trailbot' walks the party to guide step 2 ('objective', objective floor 1) at (-187.6, -427.5) - 179 yd to go
BotAI: 'Trailbot' starts following 'Ownertirty' (distance 2)
Bot 'Trailbot' is inside instance map 36; following 'Ownertirty' (the group leader; guide route held)
Bot 'Trailbot': the run's human leash has the follow layer's anchor on 'Ownertirty' *suspended* - for as long as the hold lasts the party holds where it stands instead of walking back onto her (Bot.Follow.Enabled = true)
Bot 'Trailbot': the run's human leash has released - the follow layer's anchor on 'Ownertirty' is *back* and the party walks behind her again (Bot.Follow.Enabled = true)
Bot 'Everard' [spacing] steps aside from 'Furybot' (both parked 0.00 yd apart; bot 10-7)
```
plus the five `Player ... is being teleported in to map 36 (x: -14.5732, y: -385.475, z: 62.4561)`
lines of each run, and the owner's own locomotion table in section 0 (right-click = real movement,
left-click = none).

### 4.4 Death / revive
```
Bot 'Ownertirty' died in the dungeon run (death 5 of the run, 86.772514 yd from 'Hadrian') at (-104.4, -380.7, 57.4) map 36; corpse recovery brings it back at full health
Bot 'Trailbot' is alive again in the dungeon run of group Party-0-000000000002
Bot 'Hadrian' is alive again in the dungeon run of group Party-0-000000000002
Bot 'Furybot' is alive again in the dungeon run of group Party-0-000000000002
Bot 'Everard' is alive again in the dungeon run of group Party-0-000000000002
```
5 deaths in run 2 (a full party wipe: `[Trailbot] has died` / `[Hadrian] has died` /
`[Furybot] has died` in the client chat, `[You died]` for the owner), 0 in run 1. Every bot was
corpse-recovered by the run; the owner was recovered once too, then died again as a spirit-healer
ghost outside the instance and stayed dead (section 0).

### 4.5 Damage / healing
```
Bot 'Hadrian' heals 'Furybot' with ladder spell 20473 (band 85%; 'Furybot' at 100%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (ladder spell 20473, band 85%)
Bot 'Furybot' holds its swing on 'Shattered Hand Assassin' (entry 46890): its threat 5955.0 is 83% of 'Trailbot's 7181.5 (ceiling 80%, 1 enem(y/ies) in the party's fight); threat holder: 'Trailbot'
Bot 'Furybot' resumes attacking 'Shattered Hand Assassin' (entry 46890): its threat 5955.0 is 27% of 'Trailbot's 22105.5 (ceiling 80%), back under the line; threat holder: 'Trailbot'
```
Per-spell damage is carried by the verified-cast hp deltas in 4.2 (228920 4685->1423, 435222
5249->1407, 275773 6667->1407, 205021 13137->12642, 436358 8526->7924).

## 5. What this proves / does not

* **Proven:** the real click path queues Deadmines twice more (`CMSG_DF_JOIN roles: 8`,
  `Dungeons (1): 6`, proposal 2 complete, five `Result: 0` teleports); **right-click terrain with
  `autoInteract` on moves the human** (4.0 yd measured in the DB) while left-clicks never do;
  the entry settle waits for the human to *move* from her landing point before the run walks; and a
  human who is not moving ends the run at 210 s (`HumanLeashWaitSeconds` 180 + `HumanLeashGraceSeconds`
  30) with `the run stood down on its human leash`.
* **Not shown:** any 30-minute run (both were leash-terminated at 210 s / 394 s), any boss, any clear.
  The owner could not be *led*: she was never driven through a corner - the two windows ended before
  that, and after the wipe she was a stuck ghost. **The 30-minute cap is untested, not passed.**
* Everard never entered the instance (`Result: 6`) - a fill/teleport defect for the follow-up list.
