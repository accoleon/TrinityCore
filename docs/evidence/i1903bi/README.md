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
| 4 | 7 | fe19b983283 (the step: 12 points 5 yd round the tank, the most of the pack in front) | m n o | p |
| 5 | 7 (same boot as wave 4) | fe19b983283 | q r s t | - |
| 6 | 8 | a70115eb207 (the tank takes the attacker whose facing puts the most of the pack in front) | u v w x | y |

## Tank sustain by source, route pull 10 (k/s)

Reference: pull10 window (114-160 s, `../i1903bb/ref-table.txt`), healing received without Stagger, absorbs included.
Ours: `stand_table.py` window (10 s before the stand to the tank's death; the stand is the `collapse_begin` row).
VF Vital Flame 1263408, GP Gai Plin's Imperial Brew 383701, CF Celestial Fortune 216521, EoD Elixir of Determination 455179
(absorb), CI Celestial Infusion 1241059 (absorb), GotO Gift of the Ox 124507, RD Refreshing Drink 1265145, pot Concentrated
Silvermoon Health Potion 1295247; resto = every Restoration heal on the tank.

Rows from `sustain_row.py`; "behind" = landed melee hits taken at a dodge chance of 100% or more (only a hit from behind
or while casting lands there; a lower bound), steps = the tank's step-backs in the window.

| party | VF | GP | CF | EoD | Leech | CI | GotO | RD | pot | resto | total | purifies | alive after stand | behind, steps |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| reference | 77 | 66 | 56 | 41 | 32 | 32 | 27 | 14 | (15 in spirit1) | ~100 | 442 | 8 in 33 s (125-158 s) | survives | avoids 96 of 185 swings |
| before q | 40 | 6 | 24 | 12 | 15 | 34 | 14 | 0 | 0 | 82 | 234 | 2 in 16 s | 6.0 s | 5 of 18, steps 0 |
| before s | 54 | 8 | 30 | 29 | 15 | 32 | 11 | 17 | 0 | 47 | 252 | 1 in 14 s | 3.8 s | 3 of 13, steps 0 |
| w1 b | 57 | 54 | 51 | 22 | 19 | 32 | 25 | 0 | 0 | 146 | 410 | 3 in 17 s | 7.2 s | 3 of 19, steps 0 |
| w1 c | 28 | 24 | 36 | 13 | 13 | 4 | 17 | 8 | 0 | 86 | 230 | 2 in 17 s | 6.9 s | 2 of 11, steps 0 |
| w2 e | 46 | 24 | 64 | 14 | 17 | 0 | 14 | 5 | 48 | 19 | 268 | 2 in 12 s | 2.1 s | 2 of 14, steps 0 |
| w2 f | 23 | 4 | 18 | 8 | 6 | 0 | 2 | 0 | 0 | 53 | 119 | 2 in 14 s | 3.8 s | 5 of 12, steps 0 |
| w2 g | 34 | 29 | 41 | 12 | 12 | 33 | 17 | 12 | 0 | 56 | 261 | 1 in 14 s | 4.1 s | 12 of 15, steps 0 |
| w3 i | 17 | 41 | 38 | 19 | 9 | 39 | 15 | 12 | 38 | 16 | 248 | 2 in 14 s | 3.9 s | 4 of 14, steps 1 |
| w3 j | 53 | 52 | 42 | 9 | 21 | 27 | 31 | 13 | 27 | 122 | 406 | 3 in 20 s | 10.0 s | 14 of 31, steps 2 |
| w3 k | 44 | 44 | 48 | 17 | 17 | 16 | 15 | 6 | 6 | 101 | 313 | 5 in 89 s | - | 11 of 68, steps 0 |
| w4 m | 16 | 16 | 12 | 5 | 7 | 9 | 4 | 3 | 3 | 48 | 122 | 3 in 213 s | - | 11 of 49, steps 0 |
| w4 n | 7 | 21 | 23 | 5 | 5 | 9 | 8 | 6 | 12 | 29 | 125 | 2 in 47 s | - | 14 of 23, steps 0 |
| w5 t | 28 | 17 | 36 | 11 | 12 | 20 | 21 | 12 | 0 | 83 | 247 | 3 in 23 s | 12.8 s | 22 of 28, steps 3 |
| w6 v | 26 | 24 | 16 | 6 | 9 | 12 | 7 | 11 | 0 | 50 | 162 | 5 in 42 s | - | 12 of 28, steps 1 |
| w6 x | 48 | 26 | 22 | 13 | 18 | 0 | 12 | 13 | 31 | 50 | 241 | 2 in 17 s | 7.3 s | 3 of 14, steps 0 |

w1 a died in the gather (tank_health stop, 4 s later), before the stand. k, m, n, v: no `collapse_begin` row (the stand was
reached already stacked), so their window runs from the chain's begin and averages the gather walk; w5 r, w4 o, w5 q s,
w6 u w wiped before route pull 10 (not in the table).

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
   attackers behind it, and the step went straight back off the tank's facing (into a pack behind it).
   Wave 3: stepping away from the attackers' centroid moved tank j 3 yd toward its target: at j's stand the pack stood on
   both sides (Yearlings and the Matriarch at 0 degrees, Thornclaws and Tenders at 165-180 degrees off its facing; the
   creatures fighting at the wait point in front, the ones it brought behind). Wave 4-5: the step tries 12 points 5 yd
   round the tank and takes the one with the most of the pack within 12 yd in front, target in the swing arc (o 1 -> 3 to
   3 -> 5, p 2 -> 4 to 5 -> 7, t 1 -> 4, 1 -> 6). Still 22 of 28 landed hits on t from behind: t faces the Spirit of
   Hunger (each of its swings dodged at 240-1148% dodge chance) while the Matriarch, Thornclaw, Tender and Yearlings
   behind it land every swing (dodge chance climbing to 867% on Elusive Brawler stacks that no dodge spends). Wave 6:
   the tank takes the attacker whose facing puts the most of the pack in front (`BotAI::TankPackTarget`, `target.tank_pack`
   rows: v Curious Yearling 1 -> 5, 6 -> 8; u, w, y switches 1 -> 3, 2 -> 4, 3 -> 5); x 3 of 14 from behind, v 12 of 28.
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

## Check (`den-key24.stage` +24 concurrent copies, `den-key2.stage` +2; no GM command after the stage)

Route pull 10 = guide chain 21. Deaths over each party's run (`wave*-summary-*.txt`).

| party | chain 21 | stand (fighting, tank hp) | tank death after the stand | party deaths |
|---|---|---|---|---|
| w1 a | tank_health stop | - | in the gather | 10, wipe |
| w1 b | tank_health stop | 11, 64% | 7.2 s | 10, wipe |
| w1 c | gathered | 12, 96% | 6.9 s | 12, wipe |
| w2 e | tank_health stop | 12, 42% | 2.1 s | 11, wipe |
| w2 f | regroup | 13, 93% | 3.8 s | 13, wipe |
| w2 g | tank_health stop | 12, 79% | 4.1 s | 12, wipe |
| w3 i | tank_health stop | 13, 40% | 3.9 s | 11, wipe |
| w3 j | gathered (bound) | 17, 84% | 10.0 s | 11, wipe |
| w3 k | tank_health stop, collapsed | 6, 50% | 39 s (healer died first) | 7, wipe |
| w4 m | tank_health stop, collapsed | 3, 80% | survives the stand; wipe at 737 s on the rest of route pull 10 | 7 |
| w4 n | tank_health stop, collapsed | 11, 36% | 2.2 s | 9, wipe |
| w5 t | timeout | 5, 68% | 12.8 s | 10, wipe |
| w6 v | tank_health stop, collapsed | 8, 88% | about 6 s | 9, wipe |
| w6 x | tank_health stop | 11, 97% | 7.3 s | 7, wipe |
| w4 o, w5 q s, w6 u w | wiped at route pulls 3-5 (Spirit of Hunger, Matriarch, Tender) | | | |

No +24 party reaches The Hoardmonger (reference 270 s). +2 regression copies (The Hoardmonger, no deaths in any): d pulled
576.9 s, kill 34.4 s; h 537.4 s, 35.0 s; l 548.5 s, 33.1 s; p 543.1 s, 32.1 s; y 586.2 s, 32.9 s (i1903bg: 561.9-632.8 s,
33.3-37.0 s).

## Open

- The +24 tank still dies at a stand of 8 or more creatures in every party. What is left after the changes: hits from
  behind at the stand (x 3 of 14 after the target choice, v 12 of 28), synchronized swings (x second 16: 6 swings, 3.8M
  after armor in one second), the stand starting low after a `tank_health` stop (e 42%, i 40%, n 36%), the Matriarch's
  share of landed hits (25-33% against the reference's 11-14%) and the damage gap that leaves the pack fresh.
- The tank's self-healing against the reference: Vital Flame 16-57 vs 77, Celestial Fortune 12-64 vs 56, Elixir of
  Determination 5-22 vs 41, Leech 5-21 vs 32 (they follow damage dealt and purify size; not changed).
- Spinning Crane Kick 322729 is a channel: `Unit::RollMeleeOutcomeAgainst` takes dodge away from a channelling player (one
  cast per stand window); not checked against retail.
