# i1903bi: Brewmaster sustain at the route pull 10 stand, +24 (item 1903)

Base: slice/i1903bg 503f2242d99 (guide lust, Challenger's Might for neutral creatures, Matriarch damage, gather stand), linear.
Staging: `den-key24.stage` (copy of `../i1903ai/den-key24.stage`; from wave 2 the Brewmaster also carries Concentrated
Silvermoon Health Potion 271884, the reference tank's potion) and `den-key2.stage` (+2), concurrent copies per wave
(`./stack.sh stage i1903bi <file> --suffix X`), no GM command after the stage.
Readers: `stand_table.py DB RUN SUFFIX` (route pull 10 = guide chain 21, from 10 s before the stand to the tank's death:
per-second tank health, damage after armor (`orig`), staggered, health removed, healing received; damage by source,
healing received by spell, absorbs by aura, the tank's and healer's casts, purifies and cooldown rows),
`../i1903bg/run_summary.py DB RUN SUFFIX` (gathers, deaths, The Hoardmonger). Reference: `../i1903bb/ref-table.txt`,
`$RUNTIME_ROOT/evidence/i1903bb/ref-Rq8vjW6TXLaMwYPA-windows.json.zst`.

| wave | run_id | build | +24 parties | +2 party |
|---|---|---|---|---|
| before | i1903bg run 8 | 45cbb1ca75d | q s (`before-i1903bg-w5-stand-*.txt`) | - |
| 1 | 4 | 63667355317 (Anvil and Stave, pull_gather, purify banking, Niuzao/Fortifying Brew at the stand) | a b c | d |
| 2 | 5 | 6cf88b0d0b5 (Fortifying Brew projection row waits for the stand; potion in the stage) | e f g | h |
| 3 | 6 | e51a129841c (tank steps off attackers behind it before a held spot keeps it) | i j k | l |

## Tank sustain by source, route pull 10 (k/s)

Reference: pull10 window (114-160 s, `../i1903bb/ref-table.txt`), healing received without Stagger, absorbs included.
Ours: `stand_table.py` window (10 s before the stand to the tank's death; the stand is the `collapse_begin` row).
VF Vital Flame 1263408, GP Gai Plin's Imperial Brew 383701, CF Celestial Fortune 216521, EoD Elixir of Determination 455179
(absorb), CI Celestial Infusion 1241059 (absorb), GotO Gift of the Ox 124507, RD Refreshing Drink 1265145, pot Concentrated
Silvermoon Health Potion 1295247; resto = every Restoration heal on the tank.

| party | VF | GP | CF | EoD | Leech | CI | GotO | RD | pot | resto | total | purifies | alive after stand |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| reference | 77 | 66 | 56 | 41 | 32 | 32 | 27 | 14 | (15 in spirit1) | ~100 | 442 | 8 in 33 s (125-158 s) | survives |
| before q | 40 | 6 | 24 | 12 | 15 | 34 | 14 | 0 | 0 | 82 | 234 | 2 in 16 s | 6.0 s |
| before s | 54 | 8 | 30 | 29 | 15 | 32 | 11 | 17 | 0 | 47 | 252 | 1 in 14 s | 3.8 s |
| w1 b | 57 | 54 | 51 | 22 | 19 | 32 | 25 | 0 | 0 | 146 | 410 | 3 in 17 s | 7.2 s |
| w1 c | 28 | 24 | 36 | 13 | 13 | 4 | 17 | 8 | 0 | 86 | 230 | 2 in 17 s | 6.9 s |
| w2 e | 46 | 24 | 64 | 14 | 17 | 0 | 14 | 5 | 48 | 19 | 268 | 2 in 12 s | 2.1 s (stand at 42% after a tank_health stop) |
| w2 f | 23 | 4 | 18 | 8 | 6 | 0 | - | 0 | 0 | 53 | 119 | 2 in 14 s | 3.8 s |
| w2 g | 34 | 29 | 41 | 12 | 12 | 33 | 17 | 12 | 0 | 56 | 261 | 1 in 14 s | 4.1 s |

w1 a died in the gather (tank_health stop, 4 s later), before the stand.

## Causes

1. **Anvil and Stave 386937 (fixed).** `spell_monk_anvil_and_stave` cut the Brew reduction by 50% for every attacker past
   the first (five counted): 0.5 s per dodge became 0.03 s against a pack. SimulationCraft (`monk_t::assess_damage`)
   applies the full `effectN(1)/10` per dodge with no attacker term, and DB2 gives the proc no internal cooldown. The
   reference's Brew sources need it: in spirit1 (21-62 s) it purifies 9 times with one Black Ox Brew; two banked charges,
   the Black Ox refill and the Keg Smash (8 x 3 s) / Tiger Palm (6 x 1 s) reductions over 41 s give about 7.5, the other
   1.5 charges (about 30 s) come from 110 dodges (0.27 s or more each). After: Gai Plin's Imperial Brew 6-8 -> 24-54 k/s
   in the parties that purified in the stand (b, c, e, g).
2. **The stand starts without the cooldowns (changed in the rotation).** The tank spent Fortifying Brew (projection row) and
   Invoke Niuzao (`attackers >= 4`) during the gather walk, 14-21 s before the stand (before q 712.0 s, stand 726.1 s; w1 b
   FB 21 s before). Now: `pull_gather` gate (1 drawing, 2 standing, `BotDungeonMgr::PullGatherPhase`); Purifying Brew on
   Moderate Stagger waits for the second charge while drawing; Invoke Niuzao waits for the stand; Fortifying Brew's
   projection row waits for the stand unless the tank is at half health, and a stand row casts it with 5+ attackers within
   8 yd. Wave 2: Fortifying Brew lands at the stand (f 1.4 s, g 0.0 s after `collapse_begin`). The reference casts
   Celestial Infusion just before its stand (127.6 s) and Fortifying Brew mid-pull (145.3 s); ours casts Celestial
   Infusion within 1-2 s of the stand in every party (q 725.0, b, g).
3. **No health potion (staging).** The reference tank drinks Concentrated Silvermoon Health Potion (15 k/s in spirit1); ours
   had none (`consumable.none heal_potion empty`). The stage now gives 271884 (item level 295); e drank it at the stand.
4. **The pack hits the tank from behind (open, main term).** Players dodge, parry and block nothing from behind
   (`Unit::RollMeleeOutcomeAgainst`; warcraft.wiki.gg Dodge/Attack table, research run 20261220T151712Z; SimulationCraft
   models no rear attack on a tank). Landed melee hits taken in the stand window at a dodge chance of 100% or more (only a
   hit from behind or while casting lands there): g 12 of 15, f 5 of 12, a 6 of 22, q 5 of 18, b 3 of 19 (a lower bound of
   the hits from behind). Tank posture rows over waves 1-2 with 4+ attackers in reach: 2 of 4, 1 of 3, 2 of 5 behind.
   The reference avoids 91+5 of 185 swings in pull10 (Territorial Matriarch 26 of 39, Thornclaw Gatherer 34 of 55), ours
   at the stand 32-48%. `TankHoldsSpot` returns before `TankStepBack`, so a dungeon tank holding a spot never stepped off
   attackers behind it, and the step went straight back off the tank's facing (into a pack behind it). Wave 3 tests the
   step taken first and away from the attackers' centroid.
5. **The stand's intake is above the reference's average.** Damage after armor in the stand's last 3-5 s is 1.5-2.8M/s
   (the reference's 958 k/s after mitigation is a 46 s average); per creature the hits are in band (Thornclaw Gatherer
   ours 640-650k after armor vs the reference 530-590k after mitigation; Territorial Matriarch 1.5-2.4M vs 1.39-1.91M);
   ours lands more of them (item 4) and the Matriarch's share of landed hits is 25-33% against the reference's 11-14%.

Ruled out: Stagger share per hit (reference 0.77 median without other absorbs, ours 0.73-0.75 over waves 1-2), Elixir of
Determination (SimulationCraft also reads the last purify), creature melee per hit (i1903bg), healer throughput on the tank
(ours 19-146 k/s, the reference's Restoration heals on the tank about 100 k/s; no Spirit Link/Healing Tide in its pull10).

## Earthwhisper Tender at the stand

The reference's two Tenders in pull10 (instances 1 and 3; instance 3 is route pull 10's, 77 yd from the stand at
(5061, 4190) at 114.8-116.4 s) cast no Earth Bolt on the tank in 114-160 s: both melee it from 126.3 s, 2 s after the
stand begins. `ref-units.jsonl` holds only each unit's first five positions, so whether the stand point breaks their line
of sight is not readable; the outcome (melee within 2 s, no cast) is. Ours: Earth Bolt 1241214 hits the tank at 8-34 k/s
in the stand (q, b, e, g) and the far creature at every stand start is a Tender 22-62 yd away.
