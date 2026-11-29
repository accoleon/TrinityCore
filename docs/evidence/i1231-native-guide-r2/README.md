# Item 1231 run 2: the native Den of Nalorakk guide, 9 finder parties

Binary c9d0448e12 (slice/slice-i1231-r2): refs/promoted/bots (with item 1266's Nalorakk script) + cherry-pick of 5127bca9e6
(`BotGuideMgr::Load` keeps a `native` key over a non-native one; item 1221's migration stops writing the map 2825 use / gate rows)
+ `2026_11_28_04_characters_bot_dungeon_guide_native_den_of_nalorakk.sql` (replaces `2026_11_27_03_...`; compiled against the
slice's world DB by `compile_dungeon_guide.py --write` from worktree f258517, guide sha 76c25234a23a, DB2 / mmaps / nav-links
checks run, 3 kill, 18 walk (18 legs FOLLOWABLE), 2 use, 5 gate use, 17 tip; `wow-sql-migration check` verdict ok).

## Staging

45 level-90 bots (`create.sh`, `create9.sh`, `./stack.sh party` of `$ALL9`, `level.sh`, `level9.sh`, `gear90.sh`, `gear9.sh`; item
1235 / 1266's recipes with the slice name); slice bots.conf `Bot.AutoLogin.Min = 0`, `Max = 0` (only the 45 staged Co* bots online;
`stage.check` wants 45 online), `Bot.Dungeon.DungeonId = 3051`, `Bot.Dungeon.PartiesPerDungeon = 9`,
`Bot.Dungeon.QueueWithoutPlayer = 1` + `reload config`; end of round `QueueWithoutPlayer = 0` + `reload config`.
The first start was a dirty one (the `reload config` ran before `stage.check`: 30 bots already in groups); it was undone (queue off,
`group_member` empty), `stage.check` re-run 12/12 PASS (`stage.check` here expects source native, 2 `use` nav links, 5 gates) and the
round started clean at wall ms 1795921567656. The round's instances are 10-18 (later ones, 19-25, are the finder's next round, excluded).

## Result: 9 of 9 parties killed The Hoardmonger 241812, Sentinel of Winter 244100 and Nalorakk 246404 on the native guide

`b-summary.txt` (finish 3/3 for all nine), `party-report.txt` (minutes from the party's run enter):

| instance | Hoardmonger | Sentinel | Nalorakk step opens | finish | wipes (all at Nalorakk) |
|---|---|---|---|---|---|
| 10 | 12.8 | 16.9 | 16.9 | 24.6 | 0 |
| 11 | 12.8 | 16.9 | 17.0 | 28.3 | 1 |
| 12 | 13.1 | 17.3 | 17.4 | 30.1 | 2 |
| 13 | 13.5 | 17.7 | 17.7 | 24.7 | 0 |
| 14 | 13.0 | 17.1 | 17.1 | 24.8 | 1 |
| 15 | 13.4 | 17.4 | 17.5 | 31.5 | 1 |
| 16 | 13.3 | 17.3 | 17.4 | 29.8 | 1 |
| 17 | 13.2 | 17.3 | 17.4 | 24.8 | 0 |
| 18 | 12.8 | 16.9 | 17.0 | 24.5 | 0 |

0 stood down, 0 wedges classified as anything but `cohered_idle`. 0 Hoardmonger / Sentinel wipes.
Gate uses 6 per party (`Group.gate.use`, offerings) and the two Ethereal Pyre links (13 616377, 14 616428) used by all 5 members
(`pyre-uses.txt`). 0 Guide events with a Zygor step id (< 1000000000) for the Den guide in the round (`party-report.txt`, last-but-one column);
`dungeon_loaded map 2825 source native steps 20 kill_steps 3 path_points 18`, `dungeon_guide_key` shows zygor first then native at
boot (the native key replaces it), `bot_dungeon_guide` map 2825 holds one row, source native.
The `link12_5_of_5` and `anchor_hop_after_gathered` failures in `b-summary.txt` are item 1219's checks of Zygor's link 12; the native
guide's links are 13 and 14.

Regroup `gave_up` rows (hold walk, 45 s): i12 x2 (stragglers 7 yd), i15 x2 (one straggler 105 yd), both runs finished.

## Nalorakk (`round-tally.txt`, 1266's tally)

12 fights, 9 defeated, 3 evades (i12, i15, i16 pulled twice). Fury start-to-start 52.6-61.1 s, 2 Mauls per Fury, activation gap median 502 ms,
reached Zul'jarra 34 over 31 Furies (1.10 per Fury), Spectral Slash 1.83 per member per fight-minute, mark expiries clear 189/194.
1242887 hits per member in the first 60 s of each fight, highest per instance: i10 2, i11 2, i12 3, i13 3, i14 2, i15 5, i16 4, i17 2,
i18 2 (item 1231 run 1: 38 in instances 6/7, 22-32 elsewhere; item 1266 run 3 round 2: at most 4).

## Compile / stack notes

- `./stack.sh new` printed `compiled guides are already current` and `dev-loop.sh` ran no guide import; the Den native rows
  survived both (verified in the slice DB after boot).
- `dev-loop.sh` prints `WARNING drift 2026_11_25_01_characters_bot_dungeon_gate_use_links.sql` (the edited migration; re-applied, `updates`
  row RELEASED).
