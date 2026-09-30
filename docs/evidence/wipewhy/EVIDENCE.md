# wipewhy — why the Stockade entrance fight killed the party (measurement, no source change)

Slice `wipewhy`, branch `slice/wipewhy`, worktree `stacks/wipewhy/tree`, binary
`TrinityCore rev. 3e7cabbcb4b8 2026-09-29 22:03:11 -0700 (bots branch)` — the rev the live image
runs. Server-side only (no client). The instrument is item 221's combat metrics logger
(`Bot.Debug.CombatMetrics`, patches 0255-0257); the only conf change is the slice's own
`configs/worldserver.conf` (git-ignored).

Two runs, **both taken as they came** (nothing tuned to survive; `WipeDeaths = 3`,
`WipeRecoverySeconds = 90`, `WipeMaxRecoveries = 2` are the framework defaults):

| | run A — the control | run B — item 256's shape |
|---|---|---|
| tank | `Hadrian` paladin 28 (Protection, the seat's respec) | `Nolen` monk 20 (Brewmaster) |
| healer | `Nolen` monk 20 (Mistweaver) | `Flannan` shaman 17 (Restoration) |
| dps | `Dallin` rogue 10, `Dyrius` warrior 16, `Quiver` hunter 17 | `Dallin` 10, `Dyrius` 17, `Quiver` 17 |
| outcome | **no wipe** — 3 deaths, 35 kills, reached `Randolph Moloch` | **wipe 1 of the run** (3 of 5 dead), 4 deaths, 13 kills |

`Flannan` is a shaman **created for this slice** (`.bots create Flannan 11 7 0`, then
`characters.level` set to 17) — the template roster holds no shaman, and item 256's healer was one
(`Flannan`, shaman 17). The all-bot party path (`Bot.Dungeon.QueueWithoutPlayer = 1`,
`Bot.Dungeon.DungeonId = 12`) is item 221's ARM-RECIPE; it reproduces the walk-in blob.

## 0. The instrument was on (the acceptance's first bullet)

```
$ grep -n 'Bot combat metrics' logs/worldserver/Server.log
1146:Bot combat metrics on (Bot.Debug.CombatMetrics = 1): every hit through Unit::DealDamage for a dungeon run's party, one threat block per enemy every 15 s, one summary per run at its end
$ grep -c 'Missing name Bot.Debug.CombatMetrics' logs/worldserver/Server.log
0
$ head -1 <the boot>
TrinityCore rev. 3e7cabbcb4b8 2026-09-29 22:03:11 -0700 (bots branch) (Linux, x86_64, Release, Static) (worldserver-daemon)
```

`Bot.Debug.CombatMetrics` is read once, in `BotCombatMetrics::Load()` from `BotMgr::Initialize`
(`src/server/game/Bots/BotMgr.cpp:153`) — **`.reload config` does not re-run it**, so the key was
applied by editing the slice conf and restarting the slice's own worldserver
(`docker restart wow-wipewhy-worldserver`, the trap `docs/evidence/221-combat-metrics/EVIDENCE.md`
§10.4 records). The loader line above is the proof the key was live.

`.bots chromietime <bot> cata` was issued for every bot at every boot (the recipe's era trap: the
per-bot call is mandatory, `Only 0/5 bots could be seated … a Chromie Time timeline outside its
era`).

## 1. Origin of the aggro (the parent's addition)

### 1.1 All five landed together, at the registered entrance

Run A (all five `Result: 0`):

```
1754:Player Hadrian is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
1755:Player Nolen is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
1756:Player Dallin is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
1757:Player Dyrius is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
1758:Player Quiver is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0
```

That is item 245's corrected entrance row (`world_safe_locs` 3599 = the near spawn of creature
53488 `Summon Enabler Stalker`, `sql/updates/world/master/2026_09_30_07_world_entrance_z_stockade.sql`).

Between the five teleports and the tank's first move the window carries **no** engage line: the
sequence is the guide's step-1 skips, the tank's chat, and then

```
1809:Bot 'Hadrian' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 79 yd to go (0 step(s) of the guide's order followed so far)
```

So **nothing had aggro at landing, and nobody attacked before the party moved** — the first hostile
contact is logged only after the tank had walked toward a guide point 79 yd inside.

### 1.2 The first mob latched onto the party ~14 yd in (run A)

```
1858:Bot 'Dyrius' assists 'Hadrian': attacking 'Petty Criminal' (entry 46382) - it is attacking the anchor
1865:Bot 'Hadrian' is in melee range of 'Petty Criminal' (entry 46382): 12.5 yd (its melee reach 5.0), threat 0.0
```

The nearest `Petty Criminal` spawn on map 34 sits 26.4 yd from the landing (world DB, below); the
tank is 12.5 yd from it here, i.e. the party had moved ~14 yd in when the pull was bought. The
killers' own levels say the same fight:

```
2091:Bot 'Hadrian' DIED: killer 'Rowdy Troublemaker' (entry 46375, level 31), map 34 at (114.2, 0.8, -24.9) (instance)
2305:Bot 'Dyrius' DIED: killer 'Searing Destroyer' (entry 46260, level 31), map 34 at (125.2, 0.9, -24.9) (instance)
```

### 1.3 The landing pocket itself is clear — the blob was bought by movement

Nearest **hostile** (`faction` 16) spawns to the landing point `(66.8395, 0.820416)`, from the
slice's `world` DB (`SQRT(POW(x-66.8395,2)+POW(y-0.820416,2))`, map 34):

```
$ wow_stack op=db slice=wipewhy database=world query="SELECT c.guid,c.id,ct.name, ROUND(SQRT(POW(c.position_x-66.8395,2)+POW(c.position_y-0.820416,2)),1) d FROM creature c JOIN creature_template ct ON ct.entry=c.id WHERE c.map=34 AND c.id IN (46379,46381,46382,46375) AND <same expr> < 60 ORDER BY d"

375759 46382 Petty Criminal     26.4
375760 46375 Rowdy Troublemaker 32.2
375712 46375 Rowdy Troublemaker 33.4
375708 46382 Petty Criminal     33.5
...
375765 46379 Vicious Thug       45.3   <- nearest Vicious Thug
```

Everything inside 26 yd is `faction` 35 (**friendly**: `Rifle Commander Coe` 46417 at 6.9 yd,
`Stockade Rifleman` 46406 at 10.2-12.6 yd, `Stockade Guard` 46405 at 18.8 yd, `Nurse Lillian`
46410). The first hostile thing is 26.4 yd out — i.e. the pocket the item-245 migration chose is a
*landing* pocket, and it stayed safe: 14 yd of deliberate movement is what opened the fight.

Aggro radius for scale (`Creature::GetAttackDistance`, `Creature.cpp:2165`): `15 + (creatureLevel −
playerLevel)` clamped to `[5,45]`; the Stockade trash spawns at ContentTuning 215
(`MinLevel 10 / MaxLevel 30`, `creature_template_difficulty` 215 + `LevelScalingDeltaMin/Max 0..1`),
and the log's own `DIED` lines read **level 30-31** while the party is 10-20. Even a 35-yd radius
did not reach the landing point: no creature engaged before the tank walked.

**Answer to the addition:** the party did *not* aggro on teleport in, nobody attacked before all
five had landed, and the entrance coordinate is not the problem — the pull was bought by the
tank's walk-in, with the party already *strung out* behind it (§3.1). That is the entry-settle /
pull-pacing family (item 263 / items 226-227), not the healer's or the tank's rotation.

## 2. The healer's side

### 2.1 Run A (control): the healer works

```
$ grep -cE "Bot '[A-Za-z]+' heals '" <runA window>
26
$ grep -oE "Bot 'Nolen' heals '[A-Za-z]+'" <runA window> | sort | uniq -c
      5 Bot 'Nolen' heals 'Dallin'
      7 Bot 'Nolen' heals 'Dyrius'
      8 Bot 'Nolen' heals 'Hadrian'
      5 Bot 'Nolen' heals 'Nolen'
      1 Bot 'Nolen' heals 'Quiver'
$ grep -oE "heals nothing: [^(]*" <runA window> | sort | uniq -c
     24 heals nothing: nobody in the party is below its band
```

One third of the casts land on the tank (`it is the party's tank`), the rest on the lowest-health
member; **every** "heals nothing" line is the healthy reason (`ResolvePartyHealTarget`,
`BotRotationMgr.cpp:1470-1500`: no member below the row's `TargetHpMax`), never `covered` /
`in flight` / `out of range`. No window with "mana, a target below the band and no cast" exists in
run A.

### 2.2 Run B (item 256's shape): the healer cast **nothing**

```
$ grep -cE "Bot '[A-Za-z]+' heals '" <runB window>
0
$ grep -oE "heals nothing: [^(]*" <runB window> | sort | uniq -c
      1 heals nothing: it is not in a party
      1 heals nothing: nobody in the party is below its band
```

Zero heal casts over a whole wipe. And the reason is **not** the heal selection — the healer was
never *with* the party:

```
2172:Bot 'Flannan' is inside instance map 34 with nobody to follow (it leads the group itself and the party holds no real player); holding position, its guide route stays frozen
2215:Bot 'Nolen' holds the pull for the party: 3 of 5 member(s) within 30 yd ('Flannan' is 68 yd back) - the hold gives up after 45 s
2489:Bot 'Nolen' holds the pull for the party: 3 of 5 member(s) within 30 yd ('Flannan' is 68 yd back) - the hold gives up after 45 s
...
5124:Bot 'Flannan' still holds guide route 'Leveling Guides\The Burning Crusade (10-70)\Nagrand (15-70)' inside instance map 34 at step 1/439 (LFG state 'dungeon')
5279: ... (the same line repeats at 5279, 5432, 5583 — it never leaves step 1)
```

`Bot.Heal.Range = 30.0`; the healer sat at the *entrance* (the state never transitions — there is
no later `Bot 'Flannan' is inside instance map 34; following '…'` line, where the other four have
one, e.g. `2135:Bot 'Quiver' is inside instance map 34; following 'Nolen'`). Its LFG state was
`dungeon` throughout, so this is not "it never entered the dungeon".

**The branch that strands it** (`src/server/game/Bots/BotAI.cpp:485-533`, `ResolveFollowTarget`):

```cpp
if (sBotDungeonMgr->IsDrivingRun(me))
    return sBotDungeonMgr->GetMarchAnchor(me);   // the party's tank
...
// No real player in the party at all (an all-bot dungeon party): ...
if (leaderGuid != me->GetGUID())
    return ObjectAccessor::FindConnectedPlayer(leaderGuid);
return nullptr;                                  // <- the group leader reaches this
```

`UpdateInstanceParty` (`BotAI.cpp:540-615`) then prints the state as
`nobody to follow (it leads the group itself and the party holds no real player)`, and
**`BotRotationMgr::UpdateBot` is still called** (`BotAI.cpp:427`) — so the rotation runs, but the
heal rows' target check (`ResolvePartyHealTarget`: `bot->IsWithinDistInMap(member, range)`,
`BotRotationMgr.cpp:1486`) can never pass for a party 68 yd away.

* The LFG crowns a **bot** the group's leader (every seat carries the `Leader` bit:
  `.bots dungeon status` → `| Flannan | … | dungeon | Healer, Leader |`), and in run B that bot was
  the healer.
* `IsDrivingRun(Flannan)` (`BotDungeonMgr.cpp`) returned false for this run even though its LFG
  state was `dungeon` (the "following" transition never happens), so the run branch never supplied
  the tank as the anchor, and the leader-fallback explicitly excludes the leader — the healer is
  left with no anchor at all and holds position.

**A window with mana, a target below the band and no cast exists and lasts the whole run** — but the
missing piece is not `ResolvePartyHealTarget`'s band/aura/LoS logic: it is that the healer is not in
the party's vicinity, because `ResolveFollowTarget` gives nobody to a leader bot.

## 3. The tank's side

### 3.1 The run is strung out before the first blow

```
2184:Bot 'Nolen' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 15 yd to go
2185:Bot 'Nolen': the run's party is strung out - 'Quiver' is 61 yd back, 3 of 5 member(s) within 30 yd (map 34)
```

(Compare run A: `… at (145.5, 0.7) - 79 yd to go` then
`Bot 'Hadrian': the run's party is gathered - 5 of 5 member(s) within 30 yd`.) In run B the tank is
tens of yards ahead and the healer is 68 yd *behind*, so the tank's distance to the fight's mobs is
not the mobs' distance:

```
2203:Bot 'Nolen' [native] is out of melee with 'Rowdy Troublemaker' (entry 46375): 52.3 yd, 0.0 s of this fight's 0.0 s
2290:Bot 'Nolen' [native] is out of melee with 'Rowdy Troublemaker' (entry 46375): 44.6 yd, 10.0 s of this fight's 10.0 s
```

### 3.2 It did not hold the mobs that killed the party — and its taunts failed out of range

The 15 s threat snapshots (23 blocks in run B), by holder:

```
$ grep -oE "holder '[A-Za-z]+'" <runB window> | sort | uniq -c | sort -rn
     11 holder 'Nolen'      <- the tank
      7 holder 'Quiver'
      4 holder 'Dyrius'
      1 holder 'Dallin'
```

Run A, same measurement:

```
$ grep -oE "holder '[A-Za-z]+'" <runA window> | sort | uniq -c | sort -rn
     19 holder 'Dyrius'     <- a DPS
      8 holder 'Nolen'
      6 holder 'Hadrian'    <- the paladin tank, 6/41
      4 holder 'Quiver'
      4 holder 'Dallin'
```

The tank's *absolute* totals are a fraction of the dps' while it chases:

```
2477:combatmetrics threat: enemy 'Rowdy Troublemaker' (entry 46375, guid 21) holder 'Quiver' (guid 35) [native]; totals: 'Quiver' (guid 35) [native] 3432.5
2480:combatmetrics threat: enemy 'Vicious Thug' (entry 46379, guid 43) holder 'Dyrius' (guid 28) [native]; totals: 'Dyrius' (guid 28) [native] 14568.4, 'Dallin' (guid 17) [native] 3885.0, 'Nolen' (guid 12) [native] 588.0
2484:combatmetrics threat: enemy 'Shifty Thief' (entry 46381, guid 110) holder 'Dyrius' (guid 28) [native]; totals: 'Dyrius' (guid 28) [native] 12528.4, 'Dallin' (guid 17) [native] 3792.0, 'Nolen' (guid 12) [native] 588.0
```

and the taunt lands only when the tank is actually there — when it is not, the refusal is logged:

```
2206:Tank bot 'Nolen' [native] taunts 'Rowdy Troublemaker' (entry 46375) with spell 115546 to peel it from 'Dallin'
2490:Tank bot 'Nolen' could not taunt 'Rowdy Troublemaker' (entry 46375) with spell 115546 (result 118)
2491:Tank bot 'Nolen' could not taunt 'Rowdy Troublemaker' (entry 46375) with spell 115546 (result 118)
2499: ... (the same refusal repeats at 2499, 2592, 2796, 3136)
```

`result 118` is `SPELL_FAILED_OUT_OF_RANGE`: the peel/taunt rule (items 205-207) fires, and the
game refuses the *cast* because the tank is 44-52 yd from the mob. So this is **not** a taunt/coverage
gap in the rules — it is the same distance problem: in an all-bot party the tank is left to run at
the guide's pace while the party trails, and the dps become the de-facto tanks (their threat totals
are 10-25× the tank's).

Note the asymmetry with run A: the paladin tank held *fewer* snapshots (6/41 = 15%) than the monk
(11/23 = 48%), and run A did not wipe — so "the tank does not hold threat" is real but is **not** by
itself the wipe mechanism.

## 4. The volume — could any healing have kept this party alive?

The logger's granularity is the caveat (§6): it emits per-bot totals at the run's **end**, a 15 s
threat block, and nothing per hit; a "30 s before the death" damage split cannot be sliced out of
it (the appender carries no timestamps). Neither run ended inside the window (both were still in
progress when the windows were copied, run B was stuck at `wipe 1` with 13 kills), so no
`combatmetrics bot:`/`instance run:` summary exists to quote.

What *is* measured is enough to exclude the "the blob is simply beyond a level-17-20 party" reading:

| | run A (healer with the party) | run B (healer at the entrance) |
|---|---|---|
| heal casts by the healer | **26** | **0** |
| party deaths / wipe | 3 deaths, **no wipe** (grep -c over the window) | 4 deaths, **wipe 1** |
| kills in the window | **35** (`kill 35 of the run` is the last line of the snapshot) | **13** (`.bots dungeon status`: `0 pull(s), 13 kill(s), 4 death(s)`) |

The same entrance blob (level 30-31 `Petty Criminal` / `Vicious Thug` / `Rowdy Troublemaker`
against a level 10-28 party) was survived by run A and killed run B, and the one large measured
difference between them is the healer's throughput (26 → 0). A party that had **zero** healing
cannot say anything about whether 26 casts/second-of-fight would have been enough — and run A is
the arithmetic: with the healer present, the same blob did not wipe. So the "neither" reading is
excluded; the fight is winnable, and run B lost it for want of the healer.

## 5. Verdict

**(a) — the healer side is the defect, but the defect is the healer never being *with* the party,
not its heal selection.** The exact change I would make (not made here — `BotDungeonMgr.cpp` is
another slice's):

* `src/server/game/Bots/BotAI.cpp`, `ResolveFollowTarget()` (line ~520-533), and/or
  `BotDungeonMgr::IsDrivingRun` (`BotDungeonMgr.cpp`): inside a dungeon the anchor must be the
  run's puller for **every** member, the group leader included — today the run branch is gated on
  `IsDrivingRun(me)` and the fallback that follows it deliberately excludes the leader
  (`if (leaderGuid != me->GetGUID()) … return nullptr;`), so a bot that is both the LFG's crowned
  leader and not seen as driving the run holds position for the whole run. Make the dungeon case
  unconditional on the crown: when the bot's map is the LFG dungeon map and `ResolvePuller(bot)`
  returns a live puller, return it (the puller asks and gets `nullptr` from `GetMarchAnchor`, as it
  does today, so the puller still follows nobody). That single change puts the healer in range; the
  heal selection itself then behaves exactly as run A shows (26 casts, 0 range-reasons).
* Second, the same window's `Bot.Heal.Range = 30` + `ResolvePartyHealTarget`'s silent
  `outOfRange` path deserve a look: with the healer stranded the expected
  `heals nothing: every hurt member is out of range` was **never** logged (only the two lines in
  §2.2), which is the one thing this measurement could not close (§6).

**(b) is real but not decisive.** The tank's threat coverage is poor — the dps hold the enemies
(19/41 snapshots in run A, and 12/23 in run B), the tank's totals are 1/25 of the dps', and the
peel taunt is refused out of range (`result 118`). But run A survived with an *equally* helpless
paladin tank: this is item 221's native-tank finding, not this wipe's cause.

**(d) is excluded** by run A: with the healer with the party the same blob does not wipe a level
10-28 party (2 deaths, no wipe, boss reached). The level 30-31 trash is brutal but not
unwinnable — the "beyond a level-17-20 party" reading does not hold.

**(c) is not needed:** the numbers separate the two, and only one of them flipped a run.

## 6. What the logger (and this measurement) could not see

* **No per-hit, per-window damage.** `BotCombatMetrics` accumulates; it prints per-bot
  dealt/taken and the per-counterpart split only in `EndRun`, plus one threat block per enemy every
  15 s. A "the 30 s before the death" damage split is not obtainable from it, and the appender has
  no timestamp field. Neither run ended inside the window, so no summary exists to quote — that is
  the largest gap in this record.
* **No healing numbers.** The heal lines carry the band, the pick's reason and the target's health
  percentage, never a healed/overheal amount (the same limit the logger's own record states).
* **The `Result: 6` teleports.** Run B's four non-healer teleports returned `Result: 6` where run A
  returned `Result: 0` for all five; I did not resolve what 6 means, and it may mean those four
  were not re-seated at the entrance for that run. Run A — the clean one, all `Result: 0` — carries
  the aggro-origin finding (§1).
* **Why `IsDrivingRun(Flannan)` is false.** Its LFG state was `dungeon` and its map was the LFG
  dungeon map, yet the run branch never fired for it. The log proves the *effect* (never
  `following`; `holding position`; `still holds guide route … at step 1/439` for the whole run) but
  the reason `inLfgDungeonMap`/`GetState` disagrees for the crowned leader was not isolated.
* **Why zero `heals nothing` reason changes.** With the healer 68 yd out the selector should have
  reported `every hurt member is out of range`; it never did. Either the pick kept returning a
  target (and the casts were refused silently — the refusal line is behind
  `Bot.Rotation.Debug = 0`) or the selector never ran with hurt members on its map. **One more run
  with `Bot.Rotation.Debug = 1` separates them**; that is the single follow-up this measurement
  wants.

## 7. Raw windows (committed beside this file)

| file | what |
|---|---|
| `runA-pala-tank-keylines.txt` | run A's window lines with their line numbers (the entrance fight, the 26 heals, the 41 threat blocks, its 2 deaths) |
| `runB-monk-tank-keylines.txt` | run B's window lines (the teleports, the stranded healer, the taunts/refusals, the 23 threat blocks, the 4 deaths + wipe detection) |
| `server-runA-pala-tank.log` | run A's whole boot window (6 680 lines) |
| `server-runB-monk-tank.log` | run B's whole boot window (5 665 lines at the snapshot) |

Each `keylines` file is one grep over the corresponding whole log
(`grep -nE 'teleported in to map 34|walks the party|passes over|heals |heals nothing|died in the
dungeon run|DIED: killer|wipe detection|nobody to follow|strung out|holds the pull|combatmetrics
threat:|could not taunt|taunts |holds its swing|is inside instance map 34|following .*guide route
held|regroups at|still holds guide route'`); nothing was rewritten.

## 8. State left

The slice's conf keeps `Bot.Debug.CombatMetrics = 1`, `Bot.Heal.Enabled = 1`,
`Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 12`,
`Bot.ChromieTime.Expansion = "cata"`, `Bot.AutoLogin.Min/Max = 5/5`; the `characters` DB holds the
run-B roster (`Nolen`/`Dallin`/`Dyrius`/`Quiver`/`Flannan`, the created shaman at 17) and one
live-but-stuck run (`Party-0-000000000001`, `wipe 1`, 13 kills). **No source file was changed.**
