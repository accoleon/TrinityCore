# Raw windows (i1712bp: Shadow Priest, 3 concurrent raid finder Twin Fangs pulls per wave)
Archived under stacks/evidence-archive-2026-12-15/docs/evidence/i1712bp/ :
- 6ecf37f5631a3ab6c0fd3e111bd6f669  bots-events.sqlite (every pull 1-24; waves and builds in notes.md; pulls 4-24 with Bot.Debug.SpellHits = 1: per-hit `spellhit`, `energize`, `periodic_energize`, `spend` events)
- 499ff7da472be09c2d13ddd0c2e0983f  Server-after5.log (the after-5 boot only: pulls 22-24 on a9b4c30484; earlier boots' logs were replaced at restart)
- fb263f909e40c81e49b131ff8bc6ba74  reference-priest-events.json (`wcl-ref events 3421 --difficulty raid-finder --ability 341263,335467,8092,1227621,32379,15407,391403,120644,34914,589,1242189,1231479,199486 --limit 0 --json`)
- 4f294652611e27846775bf53736f5cfa  reference-priest-resource-cast-events.json (the same with `--type resourcechange,cast,applybuff,summon` over the Shadow spell ids)
