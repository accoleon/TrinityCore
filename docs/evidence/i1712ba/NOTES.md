# i1712ba: The Twin Fangs bot behaviour in the instance controller's tank lane

Stage: `i1712ba-3x.stage` (3 concurrent raid finder raids: vNkX default, YrXc-6, vNkX), Nek'zali `i1712ba-nek2x.stage`
(2 copies of `3470-raid-finder-nekzali-vNkXcCVTYx2p8BZD-3.stage`). Every wave's bots were logged out one by one
(`i1712ba-park.stage`) and 0 staged bots were online after each restart. Per-pull measures: `*-measures.txt`
(produced by `measure.sh` against the archived sqlite and Server.log); telemetry `--ref` per pull in
`after-pull*`, `before/`, `after2/`, `after3/`.

| wave | build | kills s | deaths | Spittle | Clotted Bolt | slam on none | Stone Breaker 1310371 | Deadly Venom | tank deluge splash hits |
|---|---|---|---|---|---|---|---|---|---|
| before | 71026709e1 | 183.8 / 166.8 / 196.8 | 0 | 0 | 0 | 0 | 0.49 / 0.85 / 0.95 | 0.11 / 0.07 / 0.13 | 0 / 0 / 0 |
| after | cfb11c2251 | 171.6 / 167.3 / 193.9 | 0 | 2 (t=1.5, t=186.5) | 0 | 0 | 1.04 / 0.63 / 0.60 | 0.15 / 0.42 / 0.19 | 1 / 5 / 0 |
| after2 | a2c1ba8472 | 170.6 / 188.9 / 190.6 | 0 | 1 (t=1.5) | 1 (t=37.5) | 0 | 0.86 / 0.81 / 1.09 | 0.15 / 0.16 / 0.04 | 0 / 0 / 0 |
| after3 | c496b7fa78 | 168.3 / 168.9 / 182.9 | 0 | 1 (t=1.5) | 0 | 0 | 0.84 / 0.61 / 1.13 | 0.16 / 0.16 / 0.02 | 1 / 0 / 0 |

Caustic Deluge (Vexhul's 1289192; splash 1289994 is a pending impact round its target, the target exempt): on the base
each tank takes one `slam_soak` walk of radius 16 per pull (the per-bot `SoakingSlam` read the Caustic Deluge pending
impact as a slam: 2 per pull, 6 in 3 pulls). On the branch the tank soak orders key on Stone Breaker 1288538 only (all
radius 3.5; 0 of radius 16 in 9 pulls; wave after3: 54 soak orders, 54 landed).

After wave, pull 2: 5 deluge splash hits on Dalitha. Dalitha (Protection warrior) cast Taunt 355 at t=0.2 s through the
rotation's peel (`untaunted` target) on Ithraz, the boss the lane gave the other tank, so the lane's taunt orders on
Vexhul were refused `cooldown` until 17.6 s. Standing in the reach of Vexhul (a boss that holds its ground) she refused
the splash escape (`escape_too_far`, limit 32.2 yd). a2c1ba8472: the peel skips the bosses of an encounter the tank lane
runs (boss peels 0 in the 6 pulls after it).

After2 pull 1, Clotted Bolt at t=37.5 s on Vlaetheika: after slam 3 of 3 landed (36.0 s) the soak set's 2500 ms gap held
the tank where the last slam fell, 1.4 yd outside the melee reach of Ithraz; the swing of Ithraz at a victim out of reach
is Clotted Bolt. c496b7fa78: between two impacts a tank out of the reach of a boss that holds its ground steps back in.

Spittle at t=1.5 s: Vexhul's first victim is a ranged damage dealer before a tank reaches it (Disorthorth in the YrXc
raid); seen on the base too (i1712ay before wave), the pull's opening, not the tank lane.
Spittle at t=186.5 s (after wave, instance 2): Haethal's still-home order was never fired; the Vile Flood front arc
avoidance held the tank's movement until Vexhul's torrent ended and the script set Vexhul back home. The i1712ay before
wave has the same t=186.5 Spittle.

Nek'zali (no `tanks` line, per-bot tank swap): 2 pulls on cfb11c2251, kills 143.5 / 145.7 s, 0 deaths; tank swaps
`stacks` at 10 stacks 3, at 8 stacks 1, `walk_out` 1; 0 tank lane orders. Earlier slices' vNkX#3 Nek'zali kills on the
bots branch: 136.6-151.7 s. The two later changes act only in an encounter with `tanks` (peel) or a tank soak set.
