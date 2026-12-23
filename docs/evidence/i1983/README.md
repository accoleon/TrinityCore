# Item 1983: Honor Their Memories kobold spawns

Migration `sql/updates/world/master/2026_12_23_81_world_memorial_site_kobold_spawns.sql`: faction 14, unit_flags2 2048,
BaseAttackTime 2000 and ContentTuningID 2677 for 215236 and 218658; 15 spawns, guids 99870101-99870115.

One wave on slice `slice-i1983`: bot Kobtest (human Warrior Arms 77, `kobold.stage`), staged at Zygor step 342.

- `check.txt` (`spawns.check`): updates row, 15 spawns, both templates and difficulty rows, DBErrors.log: 5 of 5 pass.
- `events.tsv`: step 342 (route step 560) opened 04:19:37 PST and was done after 36.7 s. Own-kill credit:
  446888 (215236) 3, 447237 (218658) 6; 3 x 8 + 6 x 14 = 108 >= 100. No `wait_respawn` bind, no death, no evade,
  unreachable or fall event for this bot. Lowest health at a logged hit during the step: 64%.
- The stage file's third quest count lands on 446887 (objective order by StorageIndex puts -1 first), so the
  Precious Gem click (445029) is not pre-completed. The guide rewound from the turn-in to step 341, the bot clicked
  it, and 78744 was turned in at step 343 at 04:21:19 (xp 3950); 78745 and 78746 were accepted.

`check.txt` and `Server.log` name the migration `2026_12_23_44_world_memorial_site_kobold_spawns.sql`: the run applied the same content under that id,
and the file was renumbered before landing.
