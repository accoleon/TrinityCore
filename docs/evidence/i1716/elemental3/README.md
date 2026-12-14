# Item 1716: Elemental shaman against its reference players (raid finder Nek'zali, YrXcwT3CxzbGtPQg#1), third pass

Slice i1716em, built from bots 35b337e746. Every wave is two concurrent raid finder Nek'zali raids of the
YrXcwT3CxzbGtPQg#1 roster (the remeasure3 p/q roster under fresh suffixes, the raid lines of elemental2/vw.stage),
`Bot.Stage.SkipFinderItemLevel = 1` in the slice's bots.conf, `Logger.spells.dmgcalc=2,Server` in its worldserver.conf.

| wave | build | stage | encounters | files |
|---|---|---|---|---|
| after 1 | 382f8c593b (Ascendance Overloads) | gh.stage (g, h) | 1, 2 | after-enc{1,2}-ref-players.{txt,json} |
| after 2 | 78af473a3d (+ Ancestor Lava Burst Elemental Fury) | ij.stage (i, j) | 3, 4 | after2-enc{3,4}-ref-players.{txt,json} |

Kills: 171.1 / 185.6 s (wave 1, in band), 188.5 s (in band) / 154.6 s (encounter 4, under the 156.1 s band: out).
`summary.txt` (from `summarize.py`): each Elemental bot's damage per second against its reference player.

Causes fixed (src/server/scripts/Spells/spell_shaman.cpp):
- spell_sha_mastery_elemental_overload: Ascendance 1219480 effect 8 Overloads came only on a successful mastery roll;
  SimulationCraft midnight (shaman_spell_t::schedule_travel) triggers them at chance 1.0 beside the roll, Feedback
  Loop rolling once per Overload source. Lava Burst Overloads per Lava Burst: 0.82 before (elemental2), 0.82-1.11
  after, reference 1.28 / 1.41.
- spell_sha_ancestor_lava_burst: Elemental Fury's critical strike damage (60188 effect 0, 105) never reached the
  Ancestor's Lava Burst 447419 (no class mask); its always-critical hits dealt 200% instead of 305%. Ancestor Lava
  Burst per hit: 19.8-20.5 k before (encounters 1, 2), 29.7-31.9 k after (encounters 3, 4), reference 30.4 k.

Open: Lava Burst 285452 per hit 85-101 k against the reference's 114-122 k outside Ascendance; on the dummy
(dummy-el.stage) our Lava Burst crit is 3.13x its pre-crit hit and 4.2-4.6x our Lightning Bolt non-crit, the
reference's 5.8-6.2x its Lightning Bolt non-crit (19.5 k). No missing modifier found in DB2 or SimulationCraft.
Purging Flames' extra Lava Burst is not in the reference's events (36 / 39 Lava Burst hits for 35 / 37 casts plus
2 Ascendance Lava Bursts each), so it is not implemented. Staged crit 833 vs the reference's 1273 (and mastery 595
vs 979 for Serakrur) is the reference's Rune of Critical Power / Rune of Masterful Cunning buff at the pull.
