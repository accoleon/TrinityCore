# i1903bm: route pull 10 avoidance at +24, by term (item 1903)

Base: slice/i1903bi 91ea7e8a8f4 (Anvil and Stave, pull_gather gate, tank pack target/step), linear.
Staging: `den-key24.stage` / `den-key2.stage` (copies of `../i1903bi/`), concurrent copies per wave
(`./stack.sh stage i1903bm <file> --suffix X`), no GM command after the stage.

Readers:
- `ref_stand.py [A B]` - the reference Rq8vjW6TXLaMwYPA#1 tank's route pull 10 window from Warcraft Logs (cached):
  swings per second, landed damage per second, tank health (includeResources), landed share by source, enemy deaths,
  swings inside its Spinning Crane Kick channels. Output `ref-pull10-stand.txt` (114-160 s).
- `stand_dir.py DB RUN SUFFIX...` - ours: the gather (chain 21 begin to its stop/collapse/timeout/regroup) and the stand
  (collapse_begin, else chain begin, to the tank's death or 45 s), swings by side (`front`, new `damage.taken` field) and
  by `cast_no_defense` (new field), avoided share, swings per second, landed share by source.
- `swing_context.py DB RUN SUFFIX...` - every melee swing on the tank from chain 21 begin to its death, by what the
  tank was doing: `secure` (a `pull.secure` begin open: the gather holds to take threat on the least-held drawn
  creature), `walk` (a `pull_walk` order fired and not closed), `stand` (neither); and side and outcome.
- `gather_damage.py DB RUN SUFFIX...` - health removed from the tank in the gather by source and spell.
- `../i1903bg/run_summary.py DB RUN SUFFIX` - gathers, deaths, The Hoardmonger.

| wave | run_id | build | +24 parties | +2 party |
|---|---|---|---|---|
| 1 | 3 | 0d42278f516 (dodge/parry while channelling per spell attribute; `front`/`cast_no_defense` fields) | l m n o p q r s t u | v |
| 2 | 4 | 0b3d7797607 (+ tank pack facing: a target out of melee reach bounds the turn by the 180-degree spell arc) | a b c d e f g h i j | k |

## Terms

### 1. Dodge while channelling (fixed in the core)

- Retail rule: `SpellMisc` Attributes[10] bit 17 `SPELL_ATTR10_CAN_DODGE_PARRY_WHILE_CASTING` ("Allow Defense While
  Casting", TrinityCore's name) and bit 18 (TrinityCore `UNK18`; Cataclysm Preservation Project
  `SPELL_ATTR10_ALLOW_DEFENSE_WHILE_CHANNELING`, read in its `Unit::RollMeleeOutcomeAgainst`) mark the spells during
  which a unit keeps dodge, parry and block. 385 SpellMisc rows carry bit 17, 781 bit 18 (441 of them channels).
  Spinning Crane Kick 322729 carries bit 18 (`wowdb2 find SpellMisc --where SpellID=322729`: Attributes11=262144).
  Icy Veins (Brewmaster spell summary): the Brewmaster dodges while channelling Spinning Crane Kick. The reference:
  one Spinning Crane Kick in spirit1 (cast 29.15 s, ticks 29.15-30.59 s), the Spirit of Hunger swing at 29.31 s is a
  dodge (hitType 7) inside the channel. Research run `$RUNTIME_ROOT/research/20261220T162537Z-in-retail-world-of-warcraft-dragonflight`.
- TrinityCore removed dodge/parry/block for any cast or channel (`IsNonMeleeSpellCast(false, false, true)`), both in
  `RollMeleeOutcomeAgainst` and `MeleeSpellHitResult`.
- Fix: `Unit::IsCastingWithoutDefense()` (Unit.cpp before `RollMeleeOutcomeAgainst`): a cast with a cast time without
  bit 17 or a channel without bit 18 takes the defense away; both call sites use it. `UNK18` renamed
  `SPELL_ATTR10_CAN_DODGE_PARRY_WHILE_CHANNELING` (SharedDefines.h, enuminfo).
- Measure: the reference tank casts Spinning Crane Kick 0 times in pull10 and once in spirit1; ours 3 times over the
  whole wave 1 run (10 parties); 0 of 4393 swings on our tanks in wave 1 landed during a cast without defense. The term
  is correct now and small at the stand.

### 2. Hits from behind (main term; cause found in the gather's secure hold)

Wave 1 (8 parties at chain 21, `wave1-stand-dir.txt`, `wave1-swing-context.txt`): from the front our tanks avoid
69% of swings (gather 69/100, stand 78/113); the reference avoids 105 of 185 (57%: 91 dodge, 5 parry, 9 miss) over
114-160 s. The gap is all from behind: 98 of 311 swings came from behind and 96 of them landed. By what the tank was
doing (`swing_context.py`): during the gather's secure hold 48 of 91 swings from behind (43 landed), walking a gather
leg or the regroup 46 of 164 (43 landed), standing 17 of 47 (16 landed). Step-backs: 2.

Cause in the secure hold: `SecureDrawn` (BotPullApproachOrders.cpp) stops the tank, attacks the least-held drawn
creature and faces it (`BotAI::FaceForAction` -> `TankPackFacing`), and `TankPackFacing` keeps the target within the
swing arc (60 degrees less the margin). The least-held creature is often the Earthwhisper Tender or a Curious
Yearling on the far side of the pack (q 24.2-27.2 s, 29.8-31.7 s: secure on a Yearling, then the Tender; 10 swings
from behind, all landed), so the rest of the pack stands behind the tank while it waits.

Change (wave 2): `TankPackFacing` bounds the turn by the spell front arc (90 degrees less the margin) when the target
is out of melee reach (a ranged taunt, Keg Smash or Breath of Fire need only the 180-degree front), the swing arc
when in reach.

Wave 2 (8 parties at chain 21, `wave2-stand-dir.txt`, `wave2-swing-context.txt`):

| wave | secure: from behind / swings (landed) | walk: from behind / swings (landed) | stand: from behind / swings (landed) | stand avoided (all sides) | front avoided |
|---|---|---|---|---|---|
| reference 114-160 s | - | no swing in the gather (114-122.5 s) | - | 105 of 185 (57%) | - |
| 1 (8 parties) | 48 / 91 (43) | 46 / 164 (43) | 17 / 47 (16) | 84 of 173 (49%) | 69% |
| 2 (8 parties) | 17 / 130 (16) | 51 / 238 (48) | 16 / 109 (16) | 176 of 297 (59%) | 70% |

The facing change cuts the swings from behind during the secure hold from 53% to 13%; the stand's avoided share
(59%) now matches the reference's 57%. Still open: 51 of 238 swings while walking a leg or the regroup come from
behind (48 landed); the reference takes none there because its gather is 8 s (it pulls route 10 at 115 s, reaches
route 11 at 121 s and stands at 122.5 s), ours is 31-45 s over 17 legs (chain 21's 17 spawns one leg each, the
order route 10 group, Spirit of Hunger pack, route 11 group, then the (4142, -5073) group; `pull.walk_plan` rows), with
the tank walking away from the drawn creatures between legs.

The tanks still die: 7 of the 8 wave 2 tanks die in the stand 2.4-43.6 s after it begins (a 12.9 s, b 10.3 s, c 2.4 s,
d 11.3 s, f 10.5 s, h 43.6 s; e in the gather walk), with the avoided share at the reference's. g survives (a stand of
3 creatures after a `tank_health` stop with 3 spawns skipped). The open gap is no longer avoidance: the stand's
landed hits against the tank's sustain (`../i1903bi/README.md` sustain table) and the gather's length.

### 3. Synchronized swings (refuted)

The reference's stand (`ref-pull10-stand.txt`): 5-9 swings in most seconds from 125 s to 148 s (29 seconds with 4 or
more swings, busiest second 9), 3+ landed hits in 15 seconds, the most landed damage in one second 3.77M (144 s). Ours
(wave 1): busiest second 3-6 swings, 0-4 seconds with 4+ swings, most landed in one second 1.3-4.3M before armor. The
reference's stand is denser than ours; aligned swing timers are not a gap.

### 4. Territorial Matriarch's share (follows term 2)

The reference: three Matriarchs fight at the stand (instance 1 left over from earlier pulls dies at 119.8 s, instance
3 at 149.0 s, the route pull 10/11 ones (5, 8) live past 160 s); the party kills the Curious Yearlings first
(141.2-150.7 s) and the Starvation Effigy (134.6 s). The Matriarch lands 13 of 80 landed hits (16%) from 39 swings, 26
avoided (67%). Ours (wave 1 stands): the Matriarch's share of landed hits 10-38% and the Thornclaw Gatherer's 10-67%,
the creature behind the tank lands every swing (term 2). Kill order is not the gap: the reference does not kill the
Matriarch first.

### 5. Stand starting low (refuted as a gap)

The reference tank's health through the gather and the stand (`ref-pull10-stand.txt`): 65% at 114 s, 54% at 116 s,
48% at 123 s (the first melee swing lands at 122.5 s), 33% at 125 s, 24% at 127 s, then 95% at 129 s (Purifying Brew
129.1 s with Gai Plin's Imperial Brew, Celestial Infusion 127.6 s, Healing Wave 128.6 s). It enters its stand at
about half health and falls to a quarter. Ours enter at 14-100% (wave 1). What differs is the gather: the reference
takes no melee swing from 114 s to 122.5 s (it pulls route 10 at 115 s, rolls to route 11 at 121 s, the Spirit of
Hunger pack joins at 122 s); ours takes 3-31 swings over a 14-45 s gather, 36 of 138 landed from behind, and loses
0.9-4.1M health (`wave1-gather-damage.txt`; Stagger 0-1.6M, melee, Earth Bolt 1241214, Spirit of Hunger 1238725).

## Check (`den-key24.stage` +24 concurrent copies, `den-key2.stage` +2)

Route pull 10 = guide chain 21. `wave*-summary-*.txt` (`../i1903bg/run_summary.py`), `wave*-stand-dir.txt`.

| party | chain 21 end | stand (fighting, tank hp at collapse_begin) | tank after the stand | party deaths |
|---|---|---|---|---|
| w1 l | tank_health stop | - | dies 0.6 s after the stop (gather) | 10, wipe |
| w1 m | tank_health stop, collapse | 14, 55% | dies 4.5 s | 9, wipe |
| w1 n | tank_health stop | - | dies 6 s after the stop (regroup walk) | 8, wipe |
| w1 o | tank_health stop, collapse | 12, 44% | dies 1.4 s | 10, wipe |
| w1 p | regroup, collapse | 12, 99% | dies 5.0 s | 7, wipe |
| w1 q | tank_health, collapsed | 8, 76% | dies 10.4 s | 11, wipe |
| w1 s | timeout | 8, 60% | dies at the stand start | 6, wipe |
| w1 t | tank_health, collapsed | 5, 100% | dies 11.6 s | 3 |
| w1 r, u | wiped before route pull 10 (r 225-278 s; u at chain 21 begin 557.6 s, tank 597 s) | | | |
| w2 a | timeout, collapsed | 11, 100% | dies 12.9 s | 16, wipe |
| w2 b | gathered | 12, 54% | dies 10.3 s | 7, wipe |
| w2 c | gathered | 16, 93% | dies 2.4 s | 14, wipe |
| w2 d | timeout, collapsed | 8, 80% | dies 11.3 s | 7, wipe |
| w2 e | tank_health stop | - | dies in the gather walk | 11, wipe |
| w2 f | tank_health, collapsed | 14, 82% | dies 10.5 s | 14, wipe |
| w2 g | tank_health, collapsed (3 skipped) | 3, 51% | survives | 2 (Outlaw), run goes on |
| w2 h | tank_health stop | - | dies 43.6 s after chain begin | 11, wipe |
| w2 i, j | wiped before route pull 10 (i 210-370 s, j 72-274 s) | | | |

No +24 party reaches The Hoardmonger (reference 270 s); g is past route pull 10 at 529 s, already 259 s behind the
reference's boss pull. +2 regression: k The Hoardmonger pulled 493.3 s, kill 32.2 s, 0 deaths (wave 1 v: past chain 11,
0 deaths when wave 2's build restarted it).

## Open

- The +24 tank still dies at a stand of 8+ creatures with the reference's avoided share; next: the stand's sustain
  against the landed hits (the reference's 442 k/s; ours by source in `../i1903bi/README.md`) and the gather's length
  (31-45 s over 17 legs vs the reference's 8 s with no swing taken).
- Swings from behind while the tank walks a gather leg or the regroup (51 of 238 in wave 2).
