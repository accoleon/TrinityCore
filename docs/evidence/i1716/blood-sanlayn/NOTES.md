# Blood (San'layn) against Thaedrel, Nek'zali raid finder (YrXcwT3CxzbGtPQg#1, encounter 3470)

Slice i1716bl, roster = docs/evidence/i1716/remeasure4/p.stage and q.stage (fresh copies through `stack.sh stage --suffix`),
Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1, `Logger.spells.dmgcalc=2,Server`, `Logger.spells.dk=2,Server`.

## The reference table is wrong for Blood

`docs/reference/wcl/3470-raid-finder-nekzali.json` players[DeathKnight-Blood 1].abilities stores only four damage rows,
and for Death Strike it stores the Rune Weapon's amount (733041 = the pet's events), for Blood Boil and Vampiric Strike the
player plus the Rune Weapon. `telemetry --ref --players` therefore prints Death Strike ref_per_cast 19812 (real: 108111 per
hit by the player) and Heart Strike "0 casts" (the reference cast 36; cast_counts has `206930: 36`).
reference-blood-events.txt sums the reference's own events per ability and source: the real per-ability baseline.

## Causes found and fixed (DB2 text is the source)

1. Vampiric Strike 433895: "deals $?a137007[$s1][$s5] Shadow damage". EFFECT_0 (1.699 AP, single target) is Unholy's,
   EFFECT_4 (1.134 AP, target + 8 yd) every other spec's. Blood was hit by both (dmgcalc: `spell 433895 eff 0` and
   `eff 4` per cast): before 69.8k per player hit (enc 1), reference 24.5k; after 25.6k (enc 8).
2. Gift of the San'layn 434153: "increases the effectiveness of your Essence of the Blood Queen by
   $?a137007[$434153s1][$434153s4]%". EFFECT_0/1/6/8 (80%, Unholy) and EFFECT_3/4/7 (200%, others) all applied:
   x1.8 x3.0 = x5.4. dmgcalc before: Death Strike `433925:p188.99998` at 7 stacks (7 x 5% x 5.4); after `433925:p105` (x3).
3. Vampiric Strike heal 434422: EFFECT_0 (heal pct) has no base points; the percent is $434422s2 (Unholy) / s3 (Blood),
   so every Vampiric Strike healed 0. Now 2% (EFFECT_2) for Blood.
4. Infliction of Sorrow 434143: the script read Blood Plague's raw tick amount, 0 (55078 EFFECT_0 is attack power only,
   base 0), so 434144 never dealt damage (no 434144 row before). Now the estimated tick amount; it hooks EFFECT_4.
   After: 6.9k per hit vs reference 13.3k (open).
5. Death Knight Blood 12.1 Class Set 2pc 1296650 is a dummy aura: Blood Debt 1310372 never applied (reference uptime
   95.2%). Death Strike now stacks it (0.5% Strength per stack, $s1/10, 10 stacks); Marrowrend at 10 consumes it for
   Relentless Rider's Strength 1300369. After: Blood Debt uptime 98.9%.

## Before / after (damage k/s of the fight, ratio to Thaedrel 69.4 k/s)

| pull | build | copy | kill s | targets | active s | Blood k/s | ratio | Vampiric Strike casts | Heart Strike casts | Death Strike casts | tank damage taken | deaths |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| remeasure4 d-p | 97425aba60 | p | 165.1 | 17 | 134.6 | 58.3 | 0.84 | 16 | 36 | 30 | 3552690 | 0 |
| remeasure4 d-q | 97425aba60 | q-r | 146.5 (fast) | 9 | 102.4 | 35.9 | 0.52 | 10 | 25 | 22 | | 0 |
| enc 1 | 811a27d8f6 (bots) | p | 170.7 | 22 | 134.6 | 51.1 | 0.74 | 11 hits | 33 | 30 | 4096160 | 0 |
| enc 3 | 7fde605f44 (fixes 1-4) | q | 157.3 | 19 | 121.7 | 46.5 | 0.67 | 13 | 28 | 27 | | 0 |
| enc 4 | 7fde605f44 | p-s | 145.0 (fast) | 7 | 98.4 | 33.6 | 0.48 | 9 | 23 | 22 | | 0 |
| enc 8 | cbfae674bb (final) | p-u | 164.2 | 20 | 117.8 | 64.8 | 0.93 | 22 | 22 hits | 26 | 3915849 | 0 |
| enc 9 | cbfae674bb (final) | q-t | 142.7 (fast) | 6 | 97.1 | 40.7 | 0.59 | 7 hits | 24 hits | 21 hits | 2171112 | 0 |
| enc 10 | cbfae674bb (final) | q-v (re-pull of q) | 143.5 (fast) | 5 | 112.6 | 48.5 | 0.70 | 15 | 29 | 27 | 2457161 | 0 |
| enc 11 | cbfae674bb (final) | p-w | 159.7 | 19 | 132.1 | 57.8 | 0.83 | 13 | 38 | 28 | 2487265 | 0 |

Final build, in-band kills (156.1-195.2 s): enc 8 0.93, enc 11 0.83 (median 0.88, worst 0.83). Out of band: enc 9 0.59, enc 10 0.70.

Encounters 2, 5, 6, 7 are the earlier copies' raids queuing again after their kill (22-23 players, leftover state): not counted.
The q roster's kills keep coming out faster than the band with 6-9 targets (remeasure4 saw the same).

## Open leads

- Death Strike per player hit 54.9k (enc 8) vs reference 108.1k; crit 15/33 (45%) vs about 26/38 in the reference
  (the hits split at 64k/80k). dmgcalc without Essence: `ap 4112 apcoef 1.761 ... spellmodMul 3.59 mods[391459:p6
  273947:p8 77535:p8 137008:p169 137008:p8]`, post about 29k before crit and taken modifiers. No DB2 source found yet for
  the missing factor (SimulationCraft: no Death Strike damage multiplier besides Frenzied Bloodthirst; Coagulating Blood
  463730 is a display aura).
- Vampiric Strike casts 13-22 vs 24 (the proc 433899 rate and Dancing Rune Weapon 1 cast vs 2 per kill).
- Active time 72% (enc 8) vs 99% in the reference; q copies 62-79%.
- Anti-Magic Shell 0 casts vs 3; Raise Dead ghoul 489k (enc 8) vs reference 59k.
- Blood Boil 1.16 hits per cast (enc 8) vs 1.27 in the reference; per hit equal (15.6k vs 16.8k).
- 4pc 1296651 (Marrowrend extra Bone Shield and Bloody Demise 1310571) not implemented.
- Infliction of Sorrow 6.9k per hit vs 13.3k: the estimated tick lacks the multipliers the tick gets.
