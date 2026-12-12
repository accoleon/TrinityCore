# i1763u: Warrior Fury and Demon Hunter Devourer damage on Nek'zali raid finder, against retail

Retail: Warcraft Logs Qd8PDF6ZC7MtLWXG fight 22 (docs/reference/wcl/3470-raid-finder-nekzali-Qd8PDF6ZC7MtLWXG-22.json),
the kill roster.stage is built from (same gear and talent export strings per player). Before: slice i1763r encounter 1
(pre-fix build, same roster). After: this slice, encounters 3 and 4 (final build b36e52e20d); 1 and 2 ran on c4a4341ec1
(without the Slayer's Malice change).

Causes (server-side spell data handling, not gear or talents):
- Spite 383852: effects 0/1 are tenths of a percent; applied as 25 % per rank (50 % at 2 ranks) on Bloodthirst and
  Raging Blow damage and again on their critical strike damage. Now 5 %.
- Powerful Enrage (spell_warr_powerful_enrage on Enrage 184362) validated against the old effects 3/4, never loaded, so
  Enrage's +15 mastery points (effect 4) and Leech (effect 5) applied without the talent: Unshackled Fury 61.69 % instead
  of 40.69 % while Enraged.
- Slayer's Malice 444779: both effects' masks name Execute; Fury took 1.15 x 1.15 on Execute.
- Emptiness 1242504: the script multiplied by the stacks and the core again (haste = 0.25 % x stacks^2, +1681 % at 82
  stacks): Void Ray's 20 ticks landed within ~0.25 s and its hasted 16 s Void Metamorphosis cooldown fell under a
  second, so Void Ray was recast at 10.7-14 per minute against retail's 6.3.

Files: dummy.stage (the controlled `.bots dmgmods` checks), spell_compare.py / spell-compare.txt (per spell per kill:
hits, average, crit-free median, casts per minute), spec_0_50.py / per-spec-0-50*.txt (boss damage 0-50 s per spec, from
run T's windows.py --json; with two pulls windows.py's median picks the higher pull per window, so the per-pull file is the
fair reading), windows.txt/.json, telemetry-encounter-N-ref.{txt,json} for N = 1-4.
