# Item 1712 slice i1712ah: the Twin Fangs venom pool - liquid, and a way out for bots (3421, raid finder)

venom-pool-liquid.md: retail's pool is LiquidType 1294 (its SpellID 1315732 triggers Deadly Venom 1297338); our vmaps
hold it (WMO group 61, z 466.22) but the runtime lookup reads only the floor's group (75), so the core sees no liquid.
The proposal for the core fix is there; this branch does not change the liquid.

The fix in this branch: `swim` nav links (2026_12_15_09 characters migration, 70 rows from links.py -> swim-links.json,
radius 30) from the bed beside the platform edge to the platform, and the swim hop in BotDungeonMgr::TryNavLinkCross /
UpdateCross / UpdateStallProbe: a bot 5 yd or more below the shore in a swim mouth leaves at once, rising to the surface
above the near mouth, then crossing to the shore.

Waves (three concurrent copies of docs/reference/wcl/3421-raid-finder-twin-fangs.stage each, mkwave.py; 36 GM placements
per wave by `.bots teleport <bot> x y z`, 27 onto the bed z 444.8, 9 onto the surface z 466.2):
- wave1 (c4e74b3270: mouths 14 yd): enc 1-3, wave1-pool-exits.txt (24 placements)
- wave2 (1aceee70ce: dropped hop frees its link, mouths 20 yd): enc 4-6, wave2-pool-exits.txt
- wave3 (defb7f2213: below-shore mouths 30 yd, no island chain): enc 7-9, wave3-pool-exits.txt
- final (52bc44ad1a: a swim mouth always commits): Twin Fangs enc 10-12, Nek'zali enc 13-14 (final.stage: 3 + 2 raids),
  final-pool-exits.txt
pool.check: the link rows and the migration's updates row. Raw windows: RAW-WINDOWS.md.

| wave | bed: reached / median / worst | surface: reached / median / worst | Twin Fangs kill s (raid k/s ratio), deaths |
|---|---|---|---|
| 1 | 15/15, 7.0, 115.8 | 9/9, 4.0, 30.2 | 210.3 (0.76) 3, 201.8 (0.80) 0, 204.3 (0.79) 0 |
| 2 | 26/27, 6.8, 86.1 | 9/9, 3.7, 15.4 | 203.9 (0.79) 0, 214.8 (0.75) 1, 204.0 (0.79) 1 |
| 3 | 26/27, 4.5, 34.1 | 9/9, 3.1, 4.3 | 207.6 (0.77) 0, 206.2 (0.78) 0, 207.4 (0.77) 0 |
| final | 27/27, 4.0, 8.8 | 9/9, 3.4, 5.6 | 198.6 (0.81) 1, 205.5 (0.78) 2, 203.9 (0.79) 0 |

Nek'zali after-pulls (final): 161.0 s (1.05), 142.3 s (1.08), 0 deaths each.
Times are from the placement to the bot's first event row on the platform (z >= 467.5). A bed exit is the rise and the
crossing (about 23.6 yd up and 5-10 yd across at run speed) plus up to 1 s of probe. Surface placements need no link:
the venom surface is navmesh (area 8) joined to the platform, and the bots walk it out.
Left over: a knee_hit refusal of the first link tried under the twins' shelves (links 73, 78, 54) costs 1 s each before
the next mouth; a hazard escape drops a hop mid-rise and the next probe re-takes it.
