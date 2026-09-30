# EVIDENCE — slice `leashverify2`: the human leash (261) and the entry settle (263), live (attempt 3)

The code under test is branch `slice/leashverify` (`36b79cd5fc` the code, `9c631d1bc6` its write-up,
`dc2eca2995`/`c622c84a37`/`eb8f232eb8` its two live attempts). This slice is cut from that tip
(`stack.sh new leashverify2 --branch slice/leashverify2 --from slice/leashverify`, worktree
`stacks/leashverify2/tree`, `--bots 4 --max 12 --with-client`). Branch `slice/leashverify` is **not
touched**; `slice/leashverify2` carries the identical code plus this evidence.

Attempt 2 (`leashverify`) proved the gate, the queue, the entry and the entry settle, and got its one
leash call by distance, but its arms B/C/D never ran: it read the reset as the tank *peeling entrance
mobs off her*.

This attempt settles all four arms live, in two runs of the same slice: **arm B** in a Stormwind
Stockade run (§4); the **180 s announcement and a grace left to pass — the stand-down and the run's own
exit (arm D)** in the same run with the item-49 follow layer declared out of play (§5); and the **grace
voided by movement (arm C)** in a second run, in Shadowfang Keep (§5b). §6 names the follow layer that
blocks a long hold while it is on — the reset a next reader must take out of play to reach C/D at all.

## 0. Binary proof

```
binary   : TrinityCore rev. eb8f232eb834 2026-09-29 23:50:20 -0700 (slice/leashverify2 branch)
           (Linux, x86_64, Release, Static)
docker exec wow-leashverify2-worldserver grep -ac 'the human leash' /usr/local/bin/worldserver = 1
docker exec ... grep -ac 'entry settle'                                   = 1
grep -a -o 'the run stood down on its human leash[^"]\{0,80\}' -> the run stood down on its human leash: '{}' stayed more than Bot.Dungeon.HumanLeashYards = {:.0f} yd behind the pulle
grep -a -o 'is \*void\*[^"]\{0,60\}'                           -> is *void* - '{}' moved {:.1f} yd from where she stood when the announ
grep -a -o 'appears to be away[^"]\{0,40\}'                    -> appears to be away - I am giving up and leaving the dungeo
grep -a -o 'giving up after[^"]\{0,60\}'                       -> giving up after {:.0f} s of holding ({}) - her grace of Bot.Dungeon.HumanLe
```

Slice-local conf (`stacks/leashverify2/configs/worldserver.conf`): the five keys of items 261/263 at
their code defaults (`HumanLeashYards 15`, `HumanLeashWaitSeconds 180`, `HumanLeashGraceSeconds 30`,
`HumanLeashCallSeconds 10`, `EntrySettleTimeoutSeconds 60`), the fixture tuning attempt 2 used
(`MaxLevelDelta 3 -> 12`, `WipeRecoverySeconds 90 -> 300`, `WipeMaxRecoveries 2 -> 8`) so the low-level
pool (Conjurus 15, Nolen 20, Haiden 21, Hadrian 28) seats a 5-man and the wipe policy does not end the
scenario, and — for §5 and §5b — `Bot.Follow.Enabled = 1 -> 0`, declared there with its reason.

## 1. The geometry gate — PASS, without `--force`

```
window   : 1280x705 at 0,0  floating=''  decorations=False
screen   : 1280x720 (compositor output / X screen)
ok width_is_expected / FAIL size_is_expected / ok origin_is_0_0 / ok undecorated_measured
skew     : [0, 0]  ->  verdict : exact - captures and absolute clicks are trustworthy
```

Every `shot`/`click` below ran with that same line, no `--force`.

## 2. The queue — and the stale tick that costs a run

`i` opened the Dungeon Finder, the type dropdown was set to `Specific Dungeons` (its drawn text at
y≈265 does nothing, y≈277 selects it — attempt 2's measured +12 px), the list was scrolled to the
Classic block, `Stormwind Stockade` ticked at its drawn checkbox (257,432) and `Find Group` at
(383,495) — the 1:1 capture positions attempt 2 verified with the client's own `IsMouseOver`.

**The first join went out with two dungeons and the server picked the wrong one** — the client keeps
the previous session's tick through `/reload` (the trap the harness's own `queue` comment warns about;
the template's saved state carried `Wailing Caverns` ticked):

```
CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 5, Dungeons: 2
Player-1-00000002 joined (player), Members: Amelia. Dungeons (2): 1, 12
SMSG_LFG_QUEUE_STATUS [Player: Amelia Player-1-00000002, Account: 1] state: Proposal, dungeon: 1, ... queuedTime: 1, ...
```

The ready popup drew **Wailing Caverns** (`Dungeons (1): 1`), so the queue was left from the popup,
Wailing Caverns unticked (255,299), `Find Group` pressed again. The second join is the singleton this
fixture needs:

```
Player-1-00000002 joined (player), Members: Amelia.  Dungeons (1): 12
Player-1-00000016 joined (player), Members: Haiden.  Dungeons (1): 12
Player-1-00000017 joined (player), Members: Conjurus. Dungeons (1): 12
Player-1-0000000C joined (player), Members: Nolen.   Dungeons (1): 12
Player-1-0000000B joined (player), Members: Hadrian. Dungeons (1): 12
SMSG_LFG_QUEUE_STATUS [Player: Amelia Player-1-00000002, Account: 1] state: Proposal, dungeon: 12, ... queuedTime: 2, ...
```

(`roles: 5` = Leader|Healer, read back by the client as `GetLFGRoles true,false,true,false` — this
matters in §6.) The client's own popup then read `A group has been formed for: Stormwind Stockade`,
`Bosses Defeated: 0/3`, `Your Role: Healer`; `Enter Dungeon` at (574,301).

## 3. Entry and the entry settle (263) — re-proven

```
Player Amelia is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
Player Hadrian is being teleported in to map 34 (...) Result: 0
Player Nolen is being teleported in to map 34 (...) Result: 0
Player Haiden is being teleported in to map 34 (...) Result: 0
Player Conjurus is being teleported in to map 34 (...) Result: 0
Bot 'Conjurus': the run's landing point is (66.8, 0.8, -23.0) on map 34 - no fightable creature has it inside its own aggro radius, ...
Bot 'Conjurus': the run's *entry settle* is open - the party holds at its landing point until every live member has landed and woken up ...
```

The human was parked from the landing on, so her case was the settle's own `settle.HumanSleeping` arm —
the leash's machinery, not the safety net — and it called her at the cadence while the settle stood:

```
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - the run has landed and she has not moved from her landing point yet): Follow me, Amelia
... This way, Amelia
... Follow me, Amelia
```

One held movement key (`xdotool keydown w; sleep 0.6; xdotool keyup w`) released it:

```
Bot 'Haiden': the run's entry settle is over - 5 of 5 live member(s) are on map 34 and awake, the party's player 'Amelia' having moved 3.5 yd from her landing point; the party may advance now
Bot 'Haiden' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 79 yd to go (0 step(s) of the guide's order followed so far)
```

`EntrySettleTimeoutSeconds = 60` never fired (`grep -c "safety net\* is spent"` = 0). The landing pocket
is clean by the code's own measure, and **nothing ever peeled a creature off her**:
`grep -c "peel it from 'Amelia'"` = **0**.

## 4. Arm B — the walk back inside the leash **PASSES**

The hold engaged by distance, with the run's own yardstick:

```
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - 'Amelia' is 20 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15): Follow me, Amelia
```

She was then walked back **inside** 15 yd with the one method that works — a **held movement key**
(`xdotool keydown w; sleep 1.2; xdotool keyup w`; a world click moves her 0 yd, attempt 2's finding) —
and the run resumed, with the calls stopping:

```
Bot 'Haiden' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 56 yd to go (3 step(s) of the guide's order followed so far)
```

No leash call was made after the one above: the guide walk was re-issued and its "yd to go" moved from
79 to 56 — the walk is exactly what the hold gates (`beforeWalk`), so its re-issue *is* the resume.

Client-side artefacts of the queue, the popup and the in-world state are in
`stacks/leashverify2/client-evidence/`. **A client-side positional oracle does not exist on this
slice**: `/run print("NOW",UnitPosition("player"))` prints `NOW nil nil 34` (the map comes through, the
world x/y do not) and the harness's own state bar decodes to `unknown bar version 0` at `0,0` on this
Xvfb/window pair. Positions here are therefore the *server's* (`Bot 'Haiden' is online at
(97.5, -1.4, -24.6) map 34`, `.bots position Amelia` -> `(79.7, 0.7, -25.6)` -> 18 yd) and the leash's
own yardstick inside its call lines.

## 5. Arm D — the announcement, a grace left to pass, and the run's own exit: **PASSES**

For this phase the party's *follow layer* was taken out of play — `Bot.Follow.Enabled = 1 -> 0`,
applied with `reload config`, declared as fixture preparation in §6 (with it on, the party walks the
puller back onto her every few seconds and no hold can accumulate):

```
Bot 'Conjurus' is inside instance map 34 with nobody to follow (its group has no real player on this map); holding position, its guide route stays frozen
Bot 'Haiden' is inside instance map 34 and is the run's puller (the party's tank): it follows nobody and advances the party into the instance (guide route held)
Bot 'Nolen' / Bot 'Hadrian' ... holding position, its guide route stays frozen
```

With the puller free to walk, she was left behind at 15-22 yd and the hold ran undisturbed. One
held movement key away from the puller (`xdotool keydown s; sleep 1.5; xdotool keyup s`) put her at
22 yd — a margin over the 15 yd line, inside the hold, which the yardstick in every call line confirms.
The calls went out at the cadence, alternating, as the leash's own voice:

```
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - 'Amelia' is 15 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15): Follow me, Amelia
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - 'Amelia' is 15 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15): This way, Amelia
... (repeated every Bot.Dungeon.HumanLeashCallSeconds = 10; 11 calls in the window that ends with the announcement)
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - 'Amelia' is 22 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15): Follow me, Amelia
```

At `Bot.Dungeon.HumanLeashWaitSeconds = 180` the run said its last word — **the announcement**, in
party chat, naming her away *and* the run as giving up, with the wait it had held measured in the line:

```
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: giving up after 180 s of holding ('Amelia' is 22 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15) - her grace of Bot.Dungeon.HumanLeashGraceSeconds = 30 s starts now): Amelia appears to be away - I am giving up and leaving the dungeon.
```

The grace was then left to pass with her exactly where she stood (no input at all for the 30 s), and
the run left **through its own exit** — the per-member roll-out, the human's included, each line
carrying the whole reason:

```
Bot 'Haiden': the run stood down on its human leash: 'Amelia' stayed more than Bot.Dungeon.HumanLeashYards = 15 yd behind the puller (she was 22 yd back when the grace ended) for 210 s and did not move at all during the 30 s grace that followed the announcement (Bot.Dungeon.HumanLeashWaitSeconds = 180, HumanLeashGraceSeconds = 30) - its 5 member(s) leave the finder group and are sent out of instance map 34
Bot 'Conjurus' left the dungeon run Party-0-000000000001 (the run stood down on its human leash: ...), without the deserter: deserter aura no -> removed, random-dungeon cooldown no -> removed, and the teleport the roll-out started is in flight - left for `BotMgr::AcknowledgeTeleport` to finish (`SendBotOutOfInstance` re-checks once it lands). It is free to be picked by another fill.
Bot 'Nolen'   left the dungeon run Party-0-000000000001 (the run stood down on its human leash: ...) ...
Bot 'Hadrian' left the dungeon run Party-0-000000000001 (the run stood down on its human leash: ...) ...
Bot 'Haiden'  left the dungeon run Party-0-000000000001 (the run stood down on its human leash: ...) ...
Bot 'Amelia'  left the dungeon run Party-0-000000000001 (the run stood down on its human leash: ...) ...
Bot 'Conjurus' left the finder (...): back in Chromie Time 16 (df), the timeline this manager moved it off to fill the dungeon 12 wait.
Bot 'Conjurus' is back on world map 0; resuming guide route 'Leveling Guides\Legion (10-70)\Rogue Pickpocketing Quest Line' at step 0/48 (the instance left the cursor untouched)
instance run: 0 pull(s), 0 death(s) - group Party-0-000000000001 on LFG dungeon 12 map 34, 477 s, 11 creature(s) killed (the group is gone); the party is out of the run
```

**Measured hold: 210 s** (the 180 s wait plus the 30 s grace, both named by the run itself), the
announcement at 180 s, the grace void-free because she never moved, and the exit taken by all five
members — the human returned out of the instance, each bot back to its own Chromie Time 16 and its own
guide route.

## 5b. Arm C — the grace voided by movement **PASSES** (a second run, Shadowfang Keep)

The same slice and the same fixture state, a second queue. The popup drew `Shadowfang Keep` and the
client's own LFG probe read `GetPartyLFGID 8`; the party landed on **map 33** at a pocket the run itself
measured clean:

```
Bot 'Conjurus': the run's landing point is (-228.2, 2111.4, 76.9) on map 33 - no fightable creature has it inside its own aggro radius, so holding the party there keeps it out of a fight it did not choose (roadmap item 263)
Bot 'Conjurus': the run's *entry settle* is open - the party holds at its landing point until every live member has landed and woken up ...
Bot 'Haiden': the run's entry settle is over - 5 of 5 live member(s) are on map 33 and awake, the party's player 'Amelia' having moved 3.5 yd from her landing point; the party may advance now
```

(`Bot.Follow.Enabled = 0` for this run too — §6 — and no entry refusal: `Result: 6` = 0 in the window.)
The same held-key idiom released the settle (`xdotool keydown w; sleep 0.6; xdotool keyup w`) and the
by-distance hold took over, calling her at the run's own yardstick:

```
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - 'Amelia' is 15 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15): Follow me, Amelia
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: calling her back - 'Amelia' is 15 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15): This way, Amelia
... (alternating, one line per Bot.Dungeon.HumanLeashCallSeconds = 10, for the whole wait)
```

At 180 s the run announced, and this time she **answered** — one held key away from the puller
(`xdotool keydown s; sleep 1.4; xdotool keyup s`, after an explicit `xdotool windowfocus`), 2.2 yd,
inside the 30 s grace and still beyond 15 yd:

```
Bot 'Haiden' (tank) says in the dungeon run's party chat (the human leash: giving up after 180 s of holding ('Amelia' is 15 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15) - her grace of Bot.Dungeon.HumanLeashGraceSeconds = 30 s starts now): Amelia appears to be away - I am giving up and leaving the dungeon.
Bot 'Haiden': the run's human leash give-up is *void* - 'Amelia' moved 2.2 yd from where she stood when the announcement was made, so she is not away and the run keeps holding and calling for her (Bot.Dungeon.HumanLeashWaitSeconds = 180 starts again)
```

**The human's own client rendered both lines.** The chat frame of
`client-evidence/20260930-011656-30-armC-void.png` reads, verbatim,

```
08:16 [Party] [Haiden]: Follow me, Amelia
08:16 [Party] [Haiden]: This way, Amelia
08:16 [Party] [Haiden]: Follow me, Amelia
08:16 [Party] [Haiden]: This way, Amelia
08:16 [Party] [Haiden]: Follow me, Amelia
08:16 [Party] [Haiden]: This way, Amelia
08:16 [Party] [Haiden]: Follow me, Amelia
08:16 [Party] [Haiden]: Amelia appears to be away - I am giving up and leaving the dungeon.
```

— the leash's calls and its announcement, drawn in the party chat frame on the real client, not only in
the server log.

**What the run did after the void is in the log and is *not* a second announcement**: the hold ended
when the distance closed again (the very next hold-family lines are the item-227 *bot* gather hold —
`Bot 'Haiden' holds the pull for the party: 1 of 4 member(s) within 30 yd ('Hadrian' is 51 yd back) - the
hold gives up after 45 s`, `the run's party is strung out - 'Hadrian' is 30 yd back`), the tank pulled at
the Shadowfang entrance and `Bot 'Haiden' DIED: killer 'Corpse Eater' (entry 47134, level 30), map 33 at
(-227.6, 2150.7, 90.6) (instance)`. No call line follows the void in this window, so the re-armed 180 s
wait announced nothing further before the window closed; the **void line**, not a second announcement,
is arm C's evidence.

Client-tooling fact from this run, worth inheriting: the LFG **popup's dungeon name is the only
reliable oracle** for what a tick set means. The list scrolls between capture and click, so a row read
off one capture is not guaranteed to be the row a click lands on: the checkpoint selected as
"Stormwind Stockade" produced a *Shadowfang Keep* proposal, and a tick I had not seen was live in
another expansion block. Every queue in this session therefore ended by reading the popup, and one had
to be abandoned and retried when it named the wrong dungeon.

## 6. Why a long hold needs the follow layer out of play

**Why the hold could not accumulate before `Bot.Follow.Enabled = 0`**: with the follow on, every walk
the run issues is undone within seconds, because `BotAI::UpdateInstanceParty` walks *every* bot — the
puller included — back onto the party's real player:

```
BotAI: 'Haiden' starts following 'Amelia' (distance 2)
BotAI: 'Haiden' follows in slot 3/4 (chase angle 3.93 rad, tolerance 0.026)
... (repeated) ...
Bot 'Haiden' walks the party to guide step 1 (...) at (145.5, 0.7) - 48 yd to go (3 step(s) ...)
BotAI: 'Haiden' starts following 'Amelia' (distance 2)
```

`grep -c "starts following 'Amelia'"` = **8535** lines in the run's first phase, and the puller's
distance to guide step 1 stayed frozen at 48-49 yd across all ten `walks the party` lines, i.e. he never
arrived, he oscillated onto her. The code path is `BotAI::ResolveFollowTarget`
(`src/server/game/Bots/BotAI.cpp`), whose **first** branch returns the group's leader whenever that
leader is a real player —

```cpp
ObjectGuid const leaderGuid = group->GetLeaderGUID();
// The group's leader is the party's anchor whenever it is a real player: ...
if (leaderGuid != me->GetGUID())
    if (Player* leader = ObjectAccessor::FindConnectedPlayer(leaderGuid))
        if (IsRealPlayer(leader))
            return leader;
```

— and it precedes the in-run branch that hands the tank the anchor
(`if (sBotDungeonMgr->IsDrivingRun(me)) return sBotDungeonMgr->GetMarchAnchor(me);`, documented as "in
a run the tank is the one that walks … it follows nobody itself"). Amelia queued with the Leader role
(`roles: 5`), the fill crowned her the group leader, so the tank follows her too. Each re-approach drops
`humanYards` inside 15 yd, and `ResetHumanLeash` clears the wait **silently** — the only visible trace
of a reset is the next `walks the party` line. Attempt 2's "peeling" reading was wrong for this run
(`peel it from 'Amelia'` = 0): its 4 calls over ~2 minutes were these same holds, each lasting
~10-20 s between two follow re-approaches.

So a fixture for arm C/D has to take **one** of these out of play: the follow layer (this evidence's
`Bot.Follow.Enabled = 0`), or the human's own presence in the party (which cannot exercise the leash by
construction), or a parking spot the followers cannot path to. Sitting in a cleared entrance pocket is
*not* enough by itself — a cleared pocket is precisely what leaves the followers idle and following.

## 7. Hygiene, counts and artefacts

```
grep -c "Result: 6"  (whole run) = 0     # no entry refusal: the fresh template had lfg_data 0,
                                         # group_member 0, groups 0, no character on map 34
grep -c "heals '"    = 0
grep -c "Missing name" = 0
instance run: 0 pull(s), 0 death(s), 477 s, 11 creature(s) killed (the group is gone)
```

Two artefacts of this window a next reader must know:

1. **`Appender.Server=…,/logs/Server.log,w` truncates the file whenever the appender is reopened** — the
   `reload config` of §5 and, below, the worldserver restart both wiped `Server.log`. The verbatim
   lines of §3-§5 are the **container-bound console log** (`docker logs wow-leashverify2-worldserver`,
   which is not truncated), and that log was captured before this slice was torn down to the archive
   `stacks/leashverify2-logs-<stamp>/console.log` (6376 lines, carrying both `giving up after`
   announcements, the `is *void*` line and the stand-down), beside the moved
   `worldserver/Server.log`.
2. **The worldserver process restarted within seconds of the stand-down's roll-out** —
   `docker inspect … RestartCount = 1`, `StartedAt 2026-09-30T08:05:31Z`, and the console shows the
   fresh boot banner right after the `instance run: … the party is out of the run` summary and the two
   `Received not handled opcode [CMSG_DISCARDED_TIME_SYNC_ACKS …]` lines that follow it. **No crash
   trace was printed** (`Segmentation|Assertion|Stack trace|Aborted|terminate called` = none in the
   container log), and the run's own exit had already completed cleanly, so this is reported as an
   observed fact, not as a diagnosis: whether the roll-out is implicated could not be established
   inside this window, because the file appender's truncate-on-open destroyed the process-side trace.

## 8. What is owed

* the second-instance case `.bots teleport` of item 261's acceptance (this window used the LFG entry
  twice, once per instance, and never the `.bots teleport` route);
* the worldserver restart of §7 — take it with a stack whose file appender does not truncate
  (`Appender.Server …,w`), so the process-side trace survives and the roll-out can be cleared or
  implicated;
* upstream, from this window's own measurements: the join that carries a **stale dungeon tick** (§2),
  the follow layer of §6 (which is what actually costs a human-led run its leash wait while it is on),
  and the LFG row coordinates that a **scrolling list** makes unreliable to click from a capture (§5b).
