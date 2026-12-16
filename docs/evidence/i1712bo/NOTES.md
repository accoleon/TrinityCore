# i1712bo: Caustic Globule (item 1712)

Retail (DB2, reference vNkXcCVTYx2p8BZD#1): 1289994's effect 0 is SCHOOL_DAMAGE with EffectTriggerSpell 1289993, which the core
does not cast; 1289993 creates areatrigger 42396 for 10 s (no world rows existed). 13 splashes per Caustic Deluge, two
deluges: 26 contacts (1289201), 0 ruptures (1290338); contacts 0.3-8.6 s after their splash; the deluge target (Protection
warrior) itself touched 4. Envenomed 1310360: 10-11 applications per deluge on its target in ours and in the reference
(spell_vexhul_caustic_deluge_tick); correct, unchanged.

after1 (cd4c9f663a): 18 ruptures of 78. Every ruptured globule lay at x 688.5-695.0 (the venom between the twins); the
splash point's floor there is the pool's bed, out of reach: soakers ordered 20-28 yd away walked for 9 s and were
refused{range} at ~1 s left. Fix: the splash lands on the platform floor (|z - 468.4| <= 1.5).

after2 (56b229cd0a): 78 of 78 touched, 0 ruptures; pull 9 took 19 splash stacks (1289994, ratio 1.79): Rasarr, ordered to a
globule 20 yd off at t=15.0 s, walked through the splashes still landing (four 1289994 stacks on the way, three accidental
contacts). Fix: an areatrigger circle a pending impact still covers waits for it (or 6 s left).

after3/after4 (4bbdec3aff): 156 of 156 touched, 0 ruptures, splash stacks 0-6 per pull. Stir the Depths stacks taken while a
soak order was open: 0, 3 and 10 of 43, 61, 27 (after3); its range on the base (6 pulls, i1712bn + before) is 10-52.
summaries: before-summary.txt, after2-summary.txt, after3-summary.txt, after4-summary.txt (summarize.py).
