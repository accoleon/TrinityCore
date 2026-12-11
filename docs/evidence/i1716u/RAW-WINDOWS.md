# Raw windows (slice i1716u)

Archived under `/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-10/docs/evidence/i1716u`.
Encounters in bots-events.sqlite (`telemetry i1716u encounters`): 1, 2 = interrupted by rebuilds (trace builds, not measured);
3 = pull 1 (roster b, final code 645baeefcb); 4 = The Twin Fangs, roster b after its kill (not measured); 5 = pull 2 (roster c, final code).
Server.log, Bots.log hold the final boot. Before = stacks/evidence-archive-2026-12-10/docs/evidence/i1716s/bots-events.sqlite encounters 4, 5.
Reference events: `wcl-ref events 3470 --ability 81751,194384,<Discipline damage spells>,81700 --kills N --difficulty D --limit 0 --json`
(ref.json = the stored reference kill; refA-*.json = ranked kills per difficulty). reffitA.py writes refptsA.json from them;
reference-points.json here is refptsA.json without the Archangel-active hits, read by fit2.py / nonpar.py / groups.py.

| file | md5 |
|---|---|
| Server.log | 05a590f95324ea7692e1fa37e274baec |
| Bots.log | b51708685f2937015ff17e0c469f4600 |
| bots-events.sqlite | df92c8942403b44414ff8a0c38c8c13d |
| nekzali-a.stage.out | db0ca4647912b3bbde79427f2aee368d |
| nekzali-b.stage.out | 502c8a48bed08ea83a17700f72be0edc |
| nekzali-c.stage.out | d59d63a5bb09320d5664b7da0979235c |
| ref.json | d536337c5668b3a78959aac9c9116335 |
| refA-raid-finder.json | e2c83a67d081bccbb3c85eb8402f4dc4 |
| refA-raid-normal.json | 42f009413fe89a9d165aff03d91f8fb0 |
| refA-raid-heroic.json | 25268591f20ac6aa5303ee8f40cda112 |
| refA-raid-mythic.json | 73d32bd24aba503420331d347a13cf20 |
| refptsA.json | c4f36aad5887126579d502de827d2177 |
