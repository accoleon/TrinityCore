# Item 1780 slice i1780a: sets and reads

- before/: pulls 1-10 (bots cb485f7557): Nek'zali 3470 pulls 1-5, The Twin Fangs 3421 pulls 6-10. wave-before.stage.
- after-1/: pulls 11-21 (6f3feb4acd): Nek'zali 11-15, Twin Fangs 16-20, pull 19 = forced deaths killed one by one (wave-after.stage, 'k' raid).
- after-2/: pulls 22-32 (e66894f01d, pull plan area hits added): Nek'zali 22-26, Twin Fangs 27-30 and 32, pull 31 = forced deaths killed by three parallel console calls (wave-after2.stage, 'm' raid).
- diag/: pull 33 (098caf4fe0): one `.bots kill Livlap Tukriachelkp Dalithp` call (diag-simultaneous.stage).
- bres.txt per set: bres.py; defense.txt per set: defense.py --spells 1303196,1290338,1308556,1310371,1290662.

Defensive orders: zero predicted hits on both bosses in every set. Reads:
- Twin Fangs timeline entries carry only boss_event 1290956 Stir the Depths and melee; bot_boss_event_cast has no row for
  1303196 (Eternal Venom overload, aura-driven from 1290336 stacks) or 1290338 (Caustic Globule rupture); The Twin Fangs
  declares no ScriptedPullTimeline (only Nek'zali and the Lost Explorer do), so the pull plan has no casts for it.
- Nek'zali: the declared pull plan casts are predicted, but no learned hit takes a member below the timeline floor: the
  largest hit per member in pull 22 is Echo of Jawae 1295085 at 35.6 % of max health, lowest health after it 64.4 %.
- Twin Fangs after waves: the largest hits (pull 27) are 1303196 50.0 %, 1308556 37.2 % (lowest after 23.6 %), no death.
