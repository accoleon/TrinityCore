# Nek'zali's melee on the tanks: raid finder (3470) - the Guardian tank's Ironfur

## Question

Telemetry `--ref` put Nek'zali's melee (ability 1) on the tanks at 0.52-0.56 of the reference's damage taken per
second. Which side is off retail: her melee (a) or the bot tanks' mitigation (b)?

## Trace

Retail (`reference-tank-melee.txt`, from `wcl-ref events 3470 --difficulty raid-finder --ability 1 --kills 6`,
Nek'zali's swings only in `reference-nekzali-melee-6kills.json`, script `scripts/ref_tank_melee.py`): she dual-wields;
a main-hand swing is 363-494 k unmitigated, an off-hand swing half of that, each hand every ~3.6 s. Landed
(amount + absorbed) / unmitigated per tank: Guardian 0.22-0.37 (0.226 for Druid-Guardian#227 of vNkXcCVTYx2p8BZD#3, the
player our Neshovlaen copies), Blood 0.20-0.23, Protection Paladin 0.21, Protection Warrior 0.09-0.13 (0.132 for
Warrior-Protection#211, the player our Dardreliam copies).

Ours (`scripts/tank_melee.py` over the `Combat.damage.taken` melee events, which carry CleanDamage, armor,
versatility and the taken-modifier auras per swing): one weapon, a swing every 2.4 s, ~350-370 k per swing before
mitigation, so her raw damage per second on her tank (~150 k/s) is the retail figure (~(400 k + 200 k) / 3.6 s =
~165 k/s): side (a) is not the gap. The Warrior's landed/raw is 0.13 with armor 6792-6838 (retail combatant info for
#211: 6883), the retail value. The Guardian's landed/raw was 0.11-0.16: armor 22.8 k at the first swing climbing to
77 k (median 30.8 k), the armor reduction pinned at its 85 % cap. Retail combatant info for #227 (taken at the
pull): armor 3653.

Cause: Ironfur (192081, SPELL_AURA_MOD_ARMOR_PCT_FROM_STAT 124 % of Agility per stack; the Guardian passive 231070 "Ironfur" raises
its max stacks by 19 to 20). Each cast added a stack and renewed the duration of every stack already up, so with a
cast every ~4.5 s the stacks never fell and climbed toward 20 over the fight (5 applications, 40 refreshes, 94 %
uptime in encounter 6 of i1779b). Retail (`reference-ironfur-vNkXc3.json`, same player #227): each cast's stack
falls off on its own (27 removebuffstack for 31 casts), 2-4 stacks up. DB2 SpellMisc carries no Attributes15 bit for
192081; the fix is the spell fix `SPELL_ATTR15_AURA_HAS_SEPARATE_STACK_DURATIONS` in `SpellMgr.cpp`, the mechanism
Sanctification (433671) already uses. Nek'zali's data (DamageModifier 23.5 on raid finder) is unchanged.

## Runs

Stage `docs/reference/wcl/3470-raid-finder-nekzali-vNkXcCVTYx2p8BZD-3.stage`, five concurrent raid copies per side
(`scripts/multi_suffix.py`; `after.stage` fa-fe, `before.stage` ga-ge). The sides ran one after the other in one slice
because they need different binaries: after = 633ef65897 (encounters 1-5), before = the same tree with the SpellMgr.cpp
fix reverted in the working copy (binary `2c2a5cd3e4+`, the bots tip's behaviour; encounters 6-10). Telemetry `--ref` per pull in `after/`, `before/`; `tank-melee.txt` in each.

## Results

`results.txt`. Melee ratio before 0.41-0.58 (median 0.52), after 0.77-1.01 (median 0.81); kills 5/5 and 0 deaths
on both sides; kill time median 195.4 s before, 201.4 s after (worst 200.7 / 217.0). The Guardian's landed/raw went
from 0.114 to 0.235 (retail 0.22-0.37), its armor median from 35.6 k to 9.1 k; the Warrior is unchanged (0.13, the
retail value).
