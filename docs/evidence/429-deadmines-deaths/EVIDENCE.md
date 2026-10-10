# 429-deadmines-deaths — why bots die at the Deadmines entrance (measurement)

Slice `slice-429`, branch `slice/slice-429`, worktree `stacks/active/slice-429/tree`.
Binary (boot banner): `TrinityCore rev. 30c3befcefc8 2026-10-09 18:32:50 -0700 (bots branch)`.
One source change only: the existing item-150 `Bot '…' DIED` diagnostic in
`src/server/game/Entities/Unit/Unit.cpp` was widened to carry the killer's **max hp** and the
victim bot's **max hp** (both were otherwise unreadable per death — the metrics logger aggregates,
it does not log a hit). No SQL, no config key.

The instrument: `Bot.Debug.CombatMetrics = 1` in the slice's `configs/bots.d/bots.conf` (git-ignored),
loaded once at `BotMgr::Initialize`; the boot proves it is live:

```
Bot combat metrics on (Bot.Debug.CombatMetrics = 1): every hit through Unit::DealDamage for a dungeon run's party, one threat block per enemy every 15 s, one summary per run at its end
```
(`logs/worldserver/Bots.log`, one line per boot; combat metrics go to `Bots.log`, not `Server.log`.)

## 0. Deadmines' level range (the recipe's first ask)

`LFGDungeons.db2` id **6** = `Deadmines`, `MapID 36`, `DifficultyID 1`,
`CountTank/Healer/Damage = 1/1/3`, **`ContentTuningID 202`**.

`ContentTuning` **202** (`wow_db2 get ContentTuning --id 202`): **MinLevel 7, MaxLevel 30,
TargetLevelMin 10, TargetLevelMax 30** — i.e. the Dungeon Finder advertises a dungeon that scales
to a group inside level 7–30.

## 1. Party (1 tank / 1 healer / 3 dps, all 16–21, all inside 7–30)

Trailbot (warrior 30, the previous attempt's tank) was parked and `Nolen` (monk 21) enabled so the
party fits Deadmines' band. Logged in by the pool and seated by the finder as
Tank / Healer / Dps / Dps / Dps:

```
| Amelia         | … | questing   | protection   | in world |   paladin 17  tank
| Nolen          | … | questing   | mistweaver   | in world |   monk    21  healer
| Shank          | … | none       | assassinatio | in world |   rogue   16  dps
| Sparky         | … | none       | frost        | in world |   mage    18  dps
| Quiver         | … | none       | beast master | in world |   hunter  17  dps
```
(`.bots list`; `.bots dungeon status` shows all five LFG state `dungeon`, dungeon 6, map 36.)

Nothing was teleported or hand-placed: the finder moved them in and the run's own puller opened the
fight (`Result: 0` teleports at `(-14.5732, -385.475, 62.4561)` map 36, `logs/worldserver/Server.log`).

## 2. The instance does **not** scale to the group — it sits at a fixed level 35

The run's own final account (76 s, three wipes, the run stood down on `WipeMaxRecoveries = 2`):

```
combatmetrics run: group Party-0-000000000001 map 36 (LFG dungeon 6): 0 pull(s), 5 kill(s), 13 death(s) in 76 s; no member of the party is in its dungeon state any more (a member that never enters the world again cannot give its own place up)
```
instance run: 0 pull(s), 13 death(s) - group Party-0-000000000001 on LFG dungeon 6 map 36, 76 s, 5 creature(s) killed
```

**Every one of the 13 deaths is to the same creature at the same level while the party is 16–21:**
the `DIED` line now carries the killer's own level and pool:

```
Bot 'Amelia' DIED: killer 'Kobold Digger' (entry 48229, level 35, max hp 5047), bot max hp 5570, map 36 at (-116.2, -382.3, 58.5) (instance)
Bot 'Nolen'  DIED: killer 'Kobold Digger' (entry 48229, level 35, max hp 5047), bot max hp 7524, map 36 at (-123.0, -383.3, 59.1) (instance)
Bot 'Sparky' DIED: killer 'Kobold Digger' (entry 48229, level 35, max hp 5047), bot max hp 5265, map 36 at (-18.9, -385.1, 62.6) (instance)
```

A group of 16–21 against a **level 35** elite is not "scaling to the group": the group's target
level is 16–21, the advertised band is 7–30, and the creature is 35.

The data explains the 35. `creature_template_difficulty` (`world`) for the Deadmines killers:

```
Entry  name                 DifficultyID  ContentTuningID  HealthModifier  DamageModifier
48229  Kobold Digger        0             202              1               2
48229  Kobold Digger        1             1199             1               2
48229  Kobold Digger        2             1199             2               7
48417  Defias Blood Wizard  1             1199             5               20.8
48502  Defias Enforcer      1             1199             6               15
```

Difficulty **1** is the normal-dungeon difficulty the finder seats (`LFGDungeons.DifficultyID = 1`),
and its row is `ContentTuningID 1199`. `wow_db2 get ContentTuning --id 1199`:

```
MinLevel   35
MaxLevel   35
TargetLevelMin 0
TargetLevelMax 0
```

**CT 1199 is a fixed level-35 tuning** — MinLevel == MaxLevel == 35, no target band. Difficulty 0's
row (CT 202, the 7–30 scaling tuning) is *not* the row a normal Deadmines run uses.

The comparison with the working Stockade (item 221, LFG dungeon 12, map 34) is the same query:

```
Entry  name                DifficultyID  ContentTuningID  LevelScalingDeltaMin  LevelScalingDeltaMax
46375  Rowdy Troublemaker  1             215              1                     1
46379  Vicious Thug        1             215              1                     1
46382  Petty Criminal      1             215              0                     0
```

Stockade's difficulty-1 row scales (CT 215, the same tuning its LFG advertises); Deadmines'
difficulty-1 row is the fixed-35 CT 1199. **That mismatch is the defect.**

## 3. Per death (first 10 of the 13)

Bot class/spec/level from `characters`; `max hp` and `killer` from the widened `DIED` line
(`Bots.log`); killer totals/hits from the run's `combatmetrics split` (the killing blow is logged
at the victim's *remaining* health, so a one-shot reads exactly the victim's max hp — a damage floor,
not a ceiling).

| # | bot (class/spec/level) | bot max hp | killer (entry/level/max hp) | damage taken from that Kobold Digger | per hit | death pos vs entrance (-14.6,-385.5) |
|---|---|---|---|---|---|---|
| 1 | Amelia paladin/prot/17 | 5570 | Kobold Digger 48229 / 35 / 5047 | 10714 (2 hits) + 5570 (1 hit) | ≈5357; 5570 = full pool | (-116,-382) first cluster |
| 2 | Nolen monk/mistweaver/21 | 7524 | Kobold Digger 48229 / 35 / 5047 | 7524 (1 hit) ×2 | 7524 = full pool | (-123,-383) first cluster |
| 3 | Shank rogue/assass/16 | 3072 | Kobold Digger 48229 / 35 / 5047 | 7725 (3 hits) + 2854 (1 hit) | ≈2575 (93% of pool) | (-111,-386) first cluster |
| 4 | Amelia paladin/prot/17 | 5570 | Kobold Digger 48229 / 35 / 5047 | (as #1) | | (-45,-377) entrance |
| 5 | Quiver hunter/BM/17 | 3168 | Kobold Digger 48229 / 35 / 5047 | 6336 (2 hits) | 3168 = full pool | (-53,-371) entrance |
| 6 | Shank rogue/assass/16 | 3072 | Kobold Digger 48229 / 35 / 5047 | (as #3) | | (-47,-373) entrance |
| 7 | Nolen monk/mistweaver/21 | 7524 | Kobold Digger 48229 / 35 / 5047 | (as #2) | | (-15.7,-391) entrance |
| 8 | Sparky mage/frost/18 | 5265 | Kobold Digger 48229 / 35 / 5047 | 5265 (1 hit) ×2 | 5265 = full pool | (-18.9,-385) entrance |
| 9 | Shank rogue/assass/16 | 3072 | Kobold Digger 48229 / 35 / 5047 | (as #3) | | (-16.3,-390) entrance |
| 10 | Quiver hunter/BM/17 | 3168 | Kobold Digger 48229 / 35 / 5047 | (as #5) | | (-17.0,-389) entrance |

Raw `DIED` lines for #1–#10, `logs/worldserver/Bots.log` lines 654, 701, 720, 807, 828, 833, 855,
867, 879, 886 (the first cluster at x≈-110…-123 is the first Kobold Digger spawns; the second and
third are the landing point itself — `Bot 'Quiver': the run's … landing point is (-14.6, -385.5,
62.5)`).

Per-hit damage comes from the run-end split (`Bots.log` lines 1242–1271), verbatim:

```
combatmetrics split: 'Amelia' [native] took from 'Kobold Digger' (entry 48229): 10714 (2 hit(s))
combatmetrics split: 'Amelia' [native] took from 'Kobold Digger' (entry 48229): 5570 (1 hit(s))
combatmetrics split: 'Nolen' [native] took from 'Kobold Digger' (entry 48229): 7524 (1 hit(s))
combatmetrics split: 'Nolen' [native] took from 'Kobold Digger' (entry 48229): 7524 (1 hit(s))
combatmetrics split: 'Shank' [native] took from 'Kobold Digger' (entry 48229): 7725 (3 hit(s))
combatmetrics split: 'Shank' [native] took from 'Kobold Digger' (entry 48229): 2854 (1 hit(s))
combatmetrics split: 'Sparky' [native] took from 'Kobold Digger' (entry 48229): 5265 (1 hit(s))
combatmetrics split: 'Sparky' [native] took from 'Kobold Digger' (entry 48229): 5265 (1 hit(s))
combatmetrics split: 'Quiver' [native] took from 'Kobold Digger' (entry 48229): 6336 (2 hit(s))
```

`taken` per bot total, from `combatmetrics bot` (same file):

```
combatmetrics bot: 'Amelia' guid 2  [native] … taken 16793 (7 hit(s)) from 6 attacker(s), deaths 3
combatmetrics bot: 'Nolen'  guid 12 [native] … taken 15048 (2 hit(s)) from 2 attacker(s), deaths 2
combatmetrics bot: 'Shank'  guid 33 [native] … taken 10843 (5 hit(s)) from 3 attacker(s), deaths 4
combatmetrics bot: 'Sparky' guid 34 [native] … taken 10530 (2 hit(s)) from 2 attacker(s), deaths 1
combatmetrics bot: 'Quiver' guid 35 [native] … taken 6336  (2 hit(s)) from 1 attacker(s), deaths 2
```

**Time from combat start to death:** the item-221 appender carries **no timestamps** (the same
limit the wipewhy measurement recorded), so a per-bot clock is not obtainable. What the log does
show is that the deaths are simultaneous: the wipe detector fired three times, each with
`3 died within Bot.Dungeon.WipeWindowSeconds = 30 s`, and the whole run (5 kills, 13 deaths) lasted
**76 s** — i.e. the entrance pull resolved in seconds, not a long attrition.

## 4. Over-pull

The fight at the entrance was **three Kobold Diggers at once**, named by guid in the 15 s threat
blocks (`Bots.log` 689–691 and again 1204–1206):

```
combatmetrics threat: enemy 'Kobold Digger' (entry 48229, guid 23) holder 'Nolen' (guid 12) [native]; totals: nobody has threat on it
combatmetrics threat: enemy 'Kobold Digger' (entry 48229, guid 28) holder 'Nolen' (guid 12) [native]; totals: nobody has threat on it
combatmetrics threat: enemy 'Kobold Digger' (entry 48229, guid 54) holder 'Nolen' (guid 12) [native]; totals: nobody has threat on it
```

Three mobs × ≈2500–7500 per hit is what turns a five-bot party into 13 deaths in 76 s; it is not a
`Bot.Dungeon.PullMaxEngaged = 3` breach (the cap is 3) so much as three level-35 elites landing
on a level-16–21 party at the landing point. The bots did kill five of the level-35 mobs across the
run, so the pull *can* be won; the deaths are the cost of the level gap.

## 5. Did the healer heal?

Nolen (healer) cast **2 heals in the whole run** (`Bots.log`, `heals '` count over the run window;
the rest of its heal lines are `heals nothing`). It could not out-heal a one-shot: Nolen itself
took 7524 in a single hit **twice** (its full pool each time). The blank-reason lines that dominate
its output are the selector running with nobody below its band:

```
Bot 'Nolen' heals nothing: nobody in the party is below its band (ladder spell 116849, band 35%)
Bot 'Nolen' heals nothing:  (ladder spell 115151, band 95%)
```

So the healer is not the cause here — a 5570–7524 hp one-shot does not give a heal ladder a turn.

## 6. Item level (best effort, with a caveat)

Average of the equipped slots' `ItemSparse.ItemLevel` (from `character_inventory` bag=0 slots 0–18
joined to `item_instance`), **which is the DB2 base level, not the runtime level of a scaling/
heirloom item**:

| bot | equipped slots | avg ItemSparse.ItemLevel |
|---|---|---|
| Amelia (paladin 17) | 16 | 5.4 |
| Nolen (monk 21) | 10 | 22.4 |
| Quiver (hunter 17) | 10 | 21.4 |
| Shank (rogue 16) | 11 | 83.2 |
| Sparky (mage 18) | 10 | 13.6 |

The spread is real but not decisive: even the best-geared bot (Nolen 22.4, Shank's inflated 83.2)
was one-shot, and the killer's `DamageModifier` (Kobold Digger 2, Defias Blood Wizard 20.8,
Defias Enforcer 15) is the level-35 tuning.

## 7. Verdict

**The instance does not scale to the group; the entrance mobs are a fixed level 35.** The Dungeon
Finder's own `ContentTuningID` for Deadmines is **202 (MinLevel 7 / MaxLevel 30, target 10–30)**,
but the creatures' normal-dungeon (`DifficultyID 1`) row uses **ContentTuningID 1199, MinLevel 35 /
MaxLevel 35** — so a 16–21 party faces level-35 elites (Kobold Digger, then Defias Blood Wizard /
Defias Enforcer by the same rows). Stockade's difficulty-1 row (CT 215) scales; Deadmines' is the
fixed-35 CT 1199. The per-death numbers are the consequence: a single Kobold Digger auto-attack is
a 2575–7500 hit against 3072–7524 hp pools, so it one-shots the healer, the mage and the hunter and
two-shots the tank. Over-pull (three Kobold Diggers at once) multiplies it, but **the scaling defect
is the cause** — the item-355 party (30–42) also met level-35 mobs, i.e. the level is the same
across two very different groups.

Each claim above is backed by the quoted `Bots.log` / `Server.log` / `world` rows in §§0–6.
Files read: `stacks/active/slice-429/logs/worldserver/Bots.log`,
`…/logs/worldserver/Server.log`, `world` DB via `wow_stack db` / `wow_sql_migration`-free
`SELECT`s, and the client `ContentTuning` / `LFGDungeons` / `ItemSparse` DB2 tables via `wow_db2`.
