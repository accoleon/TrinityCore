# i1903eg: the time out of combat between pulls, Den of Nalorakk Mythic+ (item 1903)

Offline run: recorded +24 parties of i1903df, i1903dg, i1903dn and i1903dd against the retail reference
(mplus-ref 26582959, +24, Rq8vjW6TXLaMwYPA#1). No party was staged. i1903dd run 5 is added because no party of the other
three archives reaches The Hoardmonger's pull with the offerings done (17 of its 18 do).

Branch: `slice/i1903eg` = bots 75e66390504 + `slice/i1903dt` + `slice/i1918a` + this change.

## The 46-47% was mostly not time between pulls

The 46-47% of i1903df comes from a window that runs past the end of the route: 9 of 9 parties per run stood 620-830 s after
`Group.gate.failed` (`timeout`) until their log ends. The base already holds the fix (610ea964459, 4cc8bef2c5b). Up to that
point the same parties are in combat 73-81% of the time; the reference is at 87% of its 270 s at party level (81-88% per
member).

## Seconds out of combat by cause, mean per +24 party

`split.py DB RUN` (causes in its header), `ref_split.py`; per party in `split-*.txt`, `split-reference.txt`. Time after a wipe
is its own column.

| run | span s | in combat | wipe | key start | walk to pack | patrol in way | pull stands | loot window | dead | top-up | healer hold | incense | offering walk | offering click | regroup | no decision | pulls |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| df 2 | 1096 | 0.73 | 163 | 17 | 21 | 2 | 2 | 5 | 12 | 19 | 6 | 12 | 18 | 5 | 0 | 13 | 12 |
| df 3 | 949 | 0.81 | 31 | 17 | 31 | 4 | 3 | 7 | 5 | 17 | 7 | 25 | 18 | 2 | 3 | 10 | 13 |
| dg 2 | 325 | 0.77 | 32 | 17 | 14 | 1 | 2 | 2 | 0 | 0 | 2 | 2 | 0 | 0 | 0 | 3 | 4 |
| dg 3 | 492 | 0.87 | 17 | 17 | 12 | 0 | 1 | 3 | 1 | 1 | 4 | 0 | 0 | 0 | 0 | 6 | 8 |
| dg 5 | 673 | 0.82 | 16 | 19 | 18 | 2 | 2 | 5 | 12 | 7 | 6 | 6 | 12 | 1 | 5 | 8 | 9 |
| dg 6 | 366 | 0.86 | 17 | 17 | 7 | 0 | 1 | 2 | 0 | 3 | 0 | 1 | 0 | 0 | 0 | 2 | 5 |
| dn 3 | 402 | 0.85 | 11 | 17 | 18 | 0 | 2 | 4 | 1 | 2 | 3 | 2 | 0 | 0 | 0 | 0 | 6 |
| **dd 5 (to the boss)** | 1197 | 0.75 | 30 | 17 | 33 | 3 | 3 | 10 | 11 | 16 | 15 | 18 | 104 | 36 | 0 | 8 | 16 |
| reference (0-270 s) | 270 | 0.87 | 0 | 20 | 15 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |

* Mount use, countdowns and drinking: none seen in our windows; the reference neither mounts nor drinks.
* The reference's 15 s is one walk of 202 yd (13.5 yd/s: four Rolls, Tiger's Lust, Spirit Walk, Grappling Hook). Its second
  gather begins without a second out of combat: the Brewmaster is 52 yd from the creature dying at 112.2 s and 93 yd from the
  one dying at 119.8 s.
* Our tank walks 268 yd out of combat in 33 s in dd 5 (8.1 yd/s).
* Last kill to `pulling` is 4.0 s in the median (the loot window), 69 s per party in dd 5 and df 3 with the top-ups; the last
  two creatures of a pack die 9-10 s apart in the median. Healer mana at the pull: median 99%, lowest tenth 88-95%.

## Causes by seconds lost per run (dd 5), and what decides them

1. **Offerings, 140 s** (walk 104, use 36). `GateEval`/`GateAct` (`BotDungeonMgrMoveGate.cpp`; `BotGateOrders` on
   `slice/i1918c`): one spawn is chosen, the whole party walks to it, one member uses it, then the next is chosen. Party xa:
   spawns 11000492, 11000469, 11000458 (106 yd), 11000478 (137 yd), 11000453 (203 yd), 11000498, then the six urns
   12190014, 15, 13, 12, 11, 10 one after another, 26 s for objects 10-14 yd apart. Not changed here (other runs own it); the
   change is in "For the owners".
2. **From the last kill to the next contact, 57 s** (walk 33, loot window 10, stands 6, no decision 8), plus the part of the
   4 s window the split counts as fight. `BotDungeonMgr::UpdatePack` held the puller `Bot.Dungeon.LootSeconds` = 4 after every
   pack, though `LootKillBook` loots without the stand, and the next pick waited for the last creature's death. Changed.
3. **Dead 11 + top-up 16 + healer hold 15 = 42 s.** The top-up waits for 90% health, 80% healer mana and every raid buff, at
   most 25 s; then the healers' hold waits for the buffs again, at most 45 s. The buffs are the long waits: a raid buff cast in the
   0.3 s after a resurrection did not reach the resurrected member, and the rotation cast the same buff again only after a
   minute when the same number of members lacked it (`BotRotationMgrDsl.cpp`). df 3 party xe: Skyfury at -59.9 s and Mark of
   the Wild at -59.7 s miss the Outlaw resurrected at -60.0 s; top-up 25.1 s to its bound, healer hold 34.5 s, ended by the
   repeat casts at the minute. Of the 30 top-ups after a death that began with a buff missing (dd 5, df 2, df 3, dg 5)
   16 took 15 s or more, up to the 25 s bound; of the 20 without one, 1 did (15.1 s). Changed.
4. **Incense, 18 s** (two uses): the walk to it, the user's form and the 4 s cast, the party standing. Partly changed (the walk
   starts with the leftover).
5. **Key start, 17 s**: the reference needs 20 s.
6. **Patrol in way, 3 s**: `BotPullApproachOrders` holds LEG_HOLD_MS = 10 s for a roaming Spirit of Hunger, then opens anyway
   (df 3 xc 69.6-79.7 s, xa 68.8-78.9 s). Not changed.

A pull picked as a death recovery begins lost its creatures: dd 5 party xf, 386-414 s, the walk plan ran out (`walk_timeout`)
while the recovery held the tank, then `never_engaged` after 34.5 s and five creatures were skipped. Changed.

## Changes

| rule | where | what keeps it safe |
|---|---|---|
| In a keystone run the puller does not stand to loot | `BotDungeonPrepRules::LootStandMs`, `BotPrepOrders::LootStandMs` | The full window stays while a member still fights, because the healers' hold is asked only out of combat; health, mana and buff holds are asked before the pick as before. |
| The puller goes for the next pull while the last creatures die | `BotDungeonPrepRules::LeavesLeftover`, `BotPrepOrders::UpdateLeftover`, `FightsBesidesLeftover` | Every creature left fights the party, none is a boss, the last dies within `Bot.Dungeon.WalkOnLeftoverSeconds` (4) at the loss each shows over the last samples; nobody is dead, the tank is at 70% or more, the others at 60% or more, every healer is at its `ready` line, no castable raid buff is missing. The size of the next gather is still `BotGatherCapacity`'s projection from the members' pools as they are at the pick. A death, a wipe or 10 s with a creature still alive makes it the party's fight again. |
| A raid buff that missed a member is cast again after 3 s, then 10 s, then every minute | `BotRaidBuffs::RepeatWaitMs`, `RepeatNoted` | The minute stays for a member the buff cannot land on. |
| A pull picked as a recovery began starts its close-in clock and its walk plan again at the resume | `BotRecoveryOrders::PlanRun` | Only a pull nobody has fought yet; a gather in progress keeps its plan. |

What is left of the pack counts neither as the party's fight nor as a pull (density, route pick, walk clear, gather
permission, walk legs, boon), and the damage dealers' area spells may hit it while the tank draws. `BotDungeonMgr` holds only
the calls. New key `Bot.Dungeon.WalkOnLeftoverSeconds = 4`; 0 turns the second rule off. New row `Group.pull.leftover`:
`walk_on` (creatures, health, death_s, tank and lowest health), then `dead`, `fight_long` or `fight_death` with its seconds.

## Replay (`replay.py DB RUN`, per party in `replay-*.txt`)

Seconds saved per +24 party, wipes left out.

| run | loot stand | walk on | buff wait | sum | pulls walked on | refused for health | walked on in a worse state |
|---|---|---|---|---|---|---|---|
| dd 5 | 22 | 11 | 5 | 38 | 7.1 of 12.8 | 3.2 | 1.7 |
| df 2 | 13 | 5 | 7 | 25 | 4.4 of 9.1 | 2.7 | 1.0 |
| df 3 | 17 | 11 | 10 | 38 | 6.0 of 10.7 | 2.6 | 1.2 |
| dg 2 | 5 | 4 | 2 | 11 | 1.9 of 2.8 | 0.6 | 0.3 |
| dg 3 | 8 | 5 | 0 | 13 | 3.1 of 5.7 | 1.3 | 0.3 |
| dg 5 | 10 | 6 | 6 | 22 | 3.4 of 6.7 | 1.8 | 0.7 |
| dg 6 | 4 | 3 | 2 | 9 | 2.1 of 3.4 | 0.9 | 0.2 |
| dn 3 | 8 | 6 | 0 | 14 | 2.4 of 4.3 | 1.0 | 0.9 |

Worse state: at the moment the rule leaves, the tank is under 80%, or the lowest member is 10 points or more under the lowest
at the recorded pull.

The replay reads a creature's health from the damage it still takes until its death and a member's from its last `taken` row
(100% when it took nothing for 20 s, so the worse count is a lower bound). It assumes the rest of the fight goes as recorded. It
cannot show:

* whether the members kill the leftover as fast with the tank walking away from it, and whom it turns on;
* whether the melee follow a leftover that chases the tank, or the tank turns back to it (a single-pack pull walks with
  creatures on it only since this change; a gather did before);
* the size `BotGatherCapacity` chooses from the health at an earlier pick, and its learned rates with two pulls in one fight;
* the healer's mana over a whole run with 4 s less regeneration per pull;
* the clock and deaths after The Hoardmonger's pull.

At 38 s the changes take a quarter of dd 5's non-wipe loss without the key start (250 s); the offerings are 140 s of it.

## For the owners of other lanes

**`BotGateOrders` (`slice/i1918c`) and the offering choice (`slice/i1903dt`):**

1. In the lane's plan, give one Use order per free member instead of one per party: when the puller stands by the chosen spawn,
   every other unspent spawn of the gate within 40 yd that needs no fight goes to the nearest member without an open order, the
   healer last; `SettleMs` runs per order, not per party. Six urns then take one walk and one cast, about 6 s instead of 26 s.
2. An offering whose approach is clear (cost 0) and that lies farther than 40 yd: send one member (not the tank, not the healer)
   while the tank goes on with the route's next pull, and count the spawn as spent while the order is open. dd 5 xa would keep
   the walks to 11000458 and 11000478 (21 s each) off the party's clock.
3. Evaluate the gate while only a leftover fights: `BotPrepOrders::FightsBesidesLeftover(run, member)` where the lane asks
   `IsInCombat()`.

**Boon lane:** order the incense's user when the tank is within the user's walk plus form time of the spawn, not on arrival, so
the 4 s cast ends as the party gets there (up to 8 s a run).

## Checks

* `./dev-loop.sh --stack i1903eg`: clean build and boot.
* `wow-sql-migration check`: verdict ok; this change adds no SQL.
* `DBErrors.log`: the same lines as the merged base's boot, apart from creature GUIDs in two path messages.
* `tests/run-offline-tests.sh /tmp/offline` in the slice's builder: every case passed (347; 5 are new).
* `tools/tests/bot-state-teardown.py --ref`: 15 findings on the merged base and on the branch.

## Numbers for the next combined party run

From this directory, with the run's bots-events archive unpacked as `DB` (`python3 split.py DB RUN`):

| check | recorded (dd 5) | expected |
|---|---|---|
| in combat, key start to The Hoardmonger's pull | 0.75 | 0.77 or more; 0.85 or more once the offerings are shared out |
| loot window + no decision, s | 18 | 5 or less |
| walk to pack, s | 33 | 25 or less |
| top-up + healer hold, s | 31 | 20 or less |
| wipe, s, and deaths before the boss | 30 | not higher |

```
sqlite3 DB "select json_extract(payload,'\$.result'), count(*), avg(json_extract(payload,'\$.seconds')) from event
  where run_id=RUN and feature='pull' and type='leftover' group by 1"
```

`walk_on` 4-8 per party to the boss; `dead` nine times in ten and within 5 s; `fight_long` rare. If `fight_long` or deaths in
the pull after a `walk_on` stand out, set `Bot.Dungeon.WalkOnLeftoverSeconds = 0` and compare: the other three rules stay.
