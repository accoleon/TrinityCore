Item 1716, Arms warrior against the raid finder Nek'zali (3470) Warrior-Arms spec median (109.9 k/s, telemetry --wcl --difficulty raid-finder).

Median players (ref/): the ten raid finder Arms players of `wcl-ref players 3470 --difficulty raid-finder --spec Warrior-Arms`
are item level 329-336 (median 330.5), all Slayer (hero subtree 60). Among the sampled kills, the players near the median are
xaWRKvnCAwPkVhg2#1 actor 21 (item level 324, 116.6 k/s) and actor 6 (327, 102.5 k/s), MXjJDgRqy7FctnxQ#2 actor 17 (322, 106.3 k/s);
players at item level 281-292 in the same sample do 37.7-53.9 k/s, the range our item level 284 / 261 Arms bots read.
ref/median-talents-vs-yr1.txt: every talent entry, how many of the ten hold it, and whether the YrXcwT3CxzbGtPQg#1 Arms player
(our staged Yr bot) holds it. That player lacks Bloodsurge (9 of 10), Fatality (9), Tactical Edge (10), Honed Reflexes (10),
Field Dressing (10), Wrecking Throw (10), Fierce Followthrough (6) and carries Thunder Clap, Berserker Shout, Crushing Combo
(0 of 10). The Qd8PDF6ZC7MtLWXG#22 Arms player (item level 261) differs more.

Staging: median.stage / qd8-median.stage put the runes, talents, gear and flask of xaWRKvnCAwPkVhg2#1 actor 21 on the Yr#1 /
Qd8#22 roster's Arms bot (the only change to remeasure4/p.stage / cx.stage); base.stage is remeasure4/p.stage unchanged.

Code (commit 540e529d41):
- Rend 772 has only its instant damage in the spell data and nothing applied the bleed 388539: Rend, Cleave with Rend known
  and Mortal Strike under Bloodletting (below 35%) now inflict it (spell_warr_rend_bleed). Read back: spellhit rows of 388539
  for Saeleitoupe/f/g/h after the change; none before.
- Master of Warfare 1269394 (Heroic Strike's stack) effects 1 and 2 are 0 in the spell data; the per-stack 2.5% comes from the
  talent 1269306 (spell_warr_master_of_warfare_stack). Read back: Overpower spellhit mods `1269394:p0` before, `1269394:p5`
  (two stacks) after.
- 71_arms.dsl: SimulationCraft slayer_st Cleave-for-Rend lines (refresh at <= 1.5 s, or <= 10 s with Colossus Smash under 2 s;
  after Overpower at <= 5 s), Rend itself when Cleave is not talented.

compare.py -> compare.txt: each pull's Arms rows against the median player actor 21. encN-wcl.{txt,json} are
`telemetry i1716ar2 encounter N --wcl --difficulty raid-finder`.

Open: Overpower per hit 70-83 k vs the median player's 113.7 k per cast. Retail Overpower crits 63-78% of hits (amount over
unmitigatedAmount above 1.5 in wcl-ref events of vNkXcCVTYx2p8BZD#3 and 4FPYv9xTKHgcLfrM#2), Mortal Strike 45-52%, Execute
69-70%; ours 40-58% / 21-52% / 43-63% at 29.9% sheet crit. No talent in the median build found that explains a ~25-35 point
Overpower crit gap (Strength of Arms +5, Bloodletting via Rend +5). Heroic Might 1292058 (Master of Warfare 1269307: Heroic
Strike raises the next Colossus Smash's bonus) is never applied; not implemented here.

Pulls (compare.txt, kill-bands.txt). Encounters 3, 4, 10-13 are the earlier copies re-entering after a worldserver restart
with partial rosters (21-24 players): not fresh runs, not counted. Final build 540e529d41 + median Arms build, fresh copies:
Yr#1 roster e 0.92, f 0.98, g 1.06 (all faster than the 156.1 s band); Qd8#22 roster i 0.94 (196.7 s, in band), j 0.89
(189.9 s, under the band), k 0.81 (203.4 s, in band), l 0.90 (188.5 s, under the band); median of the seven 0.92, worst
0.81, 0 deaths in each. The base Yr#1 build on the final code reads 0.69 (h) against 0.60-0.62 before (a).
