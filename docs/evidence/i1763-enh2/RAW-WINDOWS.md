# Raw windows (archived outside the tree)

| path | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-12/docs/evidence/i1763-enh2/bots-events.sqlite | c72295087f92e3a2db5956478cc47a8e | slice i1763enh2 event log (sqlite `.backup`): bot Brebroularx guid 91; solo before window t 1797138601584-1797138661584 (bots 84dec72210), solo after window t 1797138979415-1797139039415 (672bbeab5f), both Rak'tul 248605 from `enh-solo-target.stage`; encounter 1 = raid finder Nek'zali kill (t 1797139305344-1797139522641) of `docs/reference/wcl/3470-raid-finder-nekzali.stage` with the fix |

`solo-before-after.txt` is the per-spell cast and damage count over the two solo windows; `kill-cast-mix.txt` is
Brebroularx's rotation casts per minute in encounter 1 against the reference player (YrXcwT3CxzbGtPQg#1) and its
damage per spell; `encounter-1-ref.txt` / `.json` is `tools/telemetry/telemetry i1763enh2 encounter 1 --ref [--json]`;
`enh-fix.check` is the migrations' and the rotation row's read-back (`observe i1763enh2 check`).
