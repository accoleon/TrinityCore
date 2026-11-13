# Raw windows (item 967)

Archived under `stacks/evidence-archive-2026-11-12/docs/evidence/item-967-stormwind-landing/`:

| file | md5 | what |
|---|---|---|
| stormwarr-steer-3494-3800.psv | 0e5406830ee5cbc4aa9c1dcd9f9d7441 | slice telemetry, bot Stormwarr, Travel.steer/executor rows: baseline stage B 3494-3591 (rev 27abd29), after-fix stage B 3635-3658 (rev 22d7a79), corridor experiment 3690-3748, moveto probes 3756-3796 |
| routes.jsonl, routes2.jsonl | e0d4574334aeebd93a106880684f40d0, 1f20d737346192438dd1bd7cc653fc4d | dev-tools/nav-links --routes inputs (landing, flight master, street, target) |
| bfs.py, bfs2.py | 0ffd34f3b23035daad163d135565c2cc, a7693dcfecaddc774229069c6d3275c5 | uncapped polygon BFS over data/mmaps map 0 (nav-links mesh reader) |

## Run 2

Archived in the same directory:

| file | md5 | what |
|---|---|---|
| run2-stormwarr-timeline.json | 2ac241dedb9c0dfed83ef5526ce2b1ad | telemetry timeline, bot Stormwarr, all events: stage B at 6b92b9c (nav_link approach 5006, navlink.cross hop 5014 / crossed 5018, trip_close arrived 5041, Guide.quest.turned_in 26394 5042), then step 21 back to Dungar Longdrink ending trip_close hop_failed 5081 |
| run2-stage-d-steer.json | 8ab715b20532534587c7f09a56f48c14 | Travel.steer/moveto rows: stage D street -> flight master, Travel.steer.nav_link_refused 'link5:mouth:4' from (-8822.4, 508.3, 105.1), walk_escape knee_hit, moveto result at z 106.6 |
| hpatch.py | c8d1bb5a07bf29d1823a1615a955b249 | nav-links mesh reader patch: a tile-border portal joins only edges whose heights lie within 2 yd |
| links.json | 46b779fcd619b95be734f840c8577a52 | the link candidate written to 2026_11_12_06_characters_bot_nav_link_stormwind_flight_master.sql |

## Run 3

Archived under `stacks/evidence-archive-2026-11-13/docs/evidence/item-967-stormwind-landing/`:

- `run3-Bots.log` md5 b2b2a2b86b4c8bf0fbe1954b952f14a7
- `run3-timeline-guid50.json` md5 9d6dac1cec62d5a955d3a5b8518f6e61
- `run3-timeline-guid51.json` md5 422bbe3488719a9ba0851cae11d43fd9
- `run3-timeline-guid52.json` md5 7f65cea95dbdafd0504010a4a6eeee3b

guid 50: stage D (street points 1-3, events 5439-6543); guids 51/52: acceptance (events 7036-7534); Bots.log: the a7709d2 boot.
