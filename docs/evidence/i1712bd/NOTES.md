# i1712bd: The Twin Fangs fidelity gaps (Stone Breaker damage, the opening Spittle, the Vile Flood home)

Stage: three copies of `docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (vNkXcCVTYx2p8BZD#1, `worldstate 31740
5`), raid finder, auto strategy. Before: the composed `i1712bd-3x.stage` on the bots tip 600bf5ae9c (encounters 1-3).
After and after2: the same file staged three times with `--suffix c/d/e` and `h/i/j` (fresh bots) after every bot of
the previous wave was logged out (`i1712bd-park*.stage`). Nek'zali: two copies of
`3470-raid-finder-nekzali-vNkXcCVTYx2p8BZD-3.stage` (`--suffix f/g`) in the after wave's boot. Per-pull measures:
`before-measures.txt`, `after-measures.txt`, `after2-measures.txt` (`measure.sh` over the archived sqlite and
Server.log); telemetry `--ref` per pull under `before/`, `after/`, `after2/`.

## Gap 1: Stone Breaker 1310371

Retail (`wcl-ref events 3421 --ability 1310371,1289153,1289092`): the reference kill has 6 Stone Breaker casts, 5 hits
on one tank (Warrior-Protection#15, the first slam struck no one: 1289153 on all 25), one target a slam, amount+absorbed
119.7k / 202k / 279k / 324k / 322k as 1289092 stacks 0-4 (+33 % each, aura 507 label 6461, TrinityCore applies it).
Over 8 ranked raid finder kills (`--kills 10`, 92 damage events) no Stone Breaker hit misses.
Bots: 1310371 is physical with DB2 DefenseType melee, so `Unit::MeleeSpellHitResult` rolls the melee miss: 6 of 72 hits
missed in i1712ba's waves (outcome `miss`, 0 damage); before wave here 2 of 18. Each miss takes a sixth off the pull's
1310371 total, which with the per-tank armor spread (Guardian druid 81-136k at 0 stacks, Protection warrior 130-150k)
is the 0.61-1.13 spread. The per-hit amounts and the one-target-a-slam match retail; the tank swap at 3 stacks puts
both sets at stacks 0-2 (retail's tank carried its stacks into the second set, 0-4).
Fix (spell data, `SpellMgr::LoadSpellInfoCorrections`): 1310371 `SPELL_ATTR3_ALWAYS_HIT`. After: 36 of 36 hits land.

## Gap 2: the opening Concentrated Spittle

Retail (`--ability 1,1295107,1295115`): the Protection warrior is in Vexhul's melee at 0.9-1.1 s and Vexhul's first
swing (1.5 s) is on it; Ithraz's first action is a Clotted Bolt at 4.4 s on the same warrior. i1712ba after3 pull 14
(instance 7): the run's puller (Haethal) aggroed Vexhul, the raid opened on Vexhul in the same tick and a Frost mage's
Ray of Frost passed Haethal's threat; the lane issued its taunt only when the victim changed (1.043 s), the taunt
landed at the next threat update (2.09 s) and the 1.5 s swing went to the mage (Spittle).
Cause: `BotTankOrders::Plan` issued a taunt only for a boss whose victim is not its lane tank.
Fix (tank lane): at the pull each boss is taunted once by its lane tank (why `opening`) within 3 s of the first plan that
sees it engaged, even when it is the boss's victim; an opening taunt lands once cast. After: opening taunts fired at
0.04 / 0.10 s; one refused `cooldown` (Dalithe's rotation had cast Taunt 355 on Ithraz at 0.04 s, before the lane's
first plan). Spittle at t < 5 s: 0 in 6 after pulls (the base wave on this stage had none either; the i1712ba waves'
1.5 s Spittles came from the YrXc raid composition).

## Gap 3: the Vile Flood still-home order

Retail (`--ability 1` melee, kills YrXc#6, vA1k#9, 4FPY#6; reference vNkX#1 ends at 160.2 s, before the Submerge):
during the torrent (172.5-186.5 s) one tank melees Vexhul in the centre hole; after it Vexhul swings at that tank at
~188.5 s, then 0-2 Spittles at 191.7-194.8 s while the tank follows Vexhul home (3 of 4 kills). The guide's
`still_home` (the tank waits by Vexhul's home) gives no Spittle; kept, as the acceptance asks 0 Spittle.
Cause (i1712ba after pull 3, Haethal): the torrent's swept arc (`NotePendingCone`, 240 deg, 52 yd from the centre hole)
counts as inside for a tank 66 yd from the centre (the cone test measures edge to edge, Vexhul's combat reach included),
so `UpdateCombatHazardAvoidance` held the tank's movement for 18.3 s and walked it to 662.7,1.8, out of Vexhul's reach
from its home; the home order (673.5,-12.4, about 70 yd from the centre) was accepted and never fired.
Fix (home order precedence, `BotAI::UpdateCombatHazardAvoidance`): a tank with an open home order skips a front arc whose
reach from its caster ends short of the home spot. After pull 4: the front arc episode clears 90 ms after the home order
and the tank walks `still_boss_home`; Spittle after the flood 0 in 6 after pulls.

## Deadly Venom (after wave pull 4, 0.66)

The Coiling Ichor bearer Vlaetheikc dropped its Congealed Gore pool at the platform's edge (674.3,-21.9); the ground-hazard
escape chose a ring spot (669.7,-28.8) whose walk crosses the venom, the liquid step-out turned it back, and the two took
turns for 22 s (22 Deadly Venom ticks). Fix (per-bot hazard engine, `EscapeSpotUsable`): a spot whose path dips into a
harmful liquid is rejected (`rejected_liquid`).

## Nek'zali (after wave boot, d4724d0ba0)

Kills 145.0 / 141.6 s, 0 deaths, 0 tank lane orders, per-bot tank swaps `stacks` at 10-14 and `walk_out`; earlier
bots-branch vNkX#3 kills: 136.6-151.7 s.
