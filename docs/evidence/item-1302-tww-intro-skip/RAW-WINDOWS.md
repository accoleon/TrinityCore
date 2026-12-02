# Item 1302 raw windows

Raw files of slice `slice-i1302`. They are copied to
`stacks/evidence-archive-2026-12-01/docs/evidence/item-1302-tww-intro-skip/` and are not kept in the tree.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 3b9763e2b52aa97c62879293e3b6160f | the slice's bot event log, runs 1-19 (17:04-19:03 PST). The timeline excerpts in this set are read from it |
| DBErrors.log | a4980125249d75dc3d4b829895bdf614 | DB errors of the last boot. `acceptance.check` line 20 finds no line naming the new entries, guids, menus or spells |
| Server.log | 0af05d3b74c64cdf965517847bd7d9fc | the worldserver log of the last boot |
| acceptance-check-output.txt | 0f68becff81e548ba482e7b1ea35e4a6 | the `observe slice-i1302 check acceptance.check` output after `saveall` at 19:03 PST |

The bots are:

- Dornhor: Horde, staged at step 1 in Orgrimmar.
- Dornelle: Alliance, a fresh bot staged at step 1 in Stormwind.
- Dornhoc: Horde, `Bot.Quest.RewardedAtAttach = ""`. This is the counterfactual.

Read them with `tools/telemetry/telemetry slice-i1302@<file> timeline <bot>`.
