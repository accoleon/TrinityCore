# Raw windows (item 1712, slice i1712n)

Archived under `stacks/evidence-archive-2026-12-14/docs/evidence/i1712n/` (not in the tree). The Server.log and DmgCalc.log
of the before, after and final boots were overwritten by the next restart (both appenders open in `w` mode); their pulls
are in `bots-events.sqlite`, and the Implosion line-of-sight read (`196278 result 71`) and the first explosion hits are
quoted in the run report.

| file | md5 | window |
|---|---|---|
| bots-events.sqlite | b901b8676a9123560c75a8081d65b5b0 | every pull of the slice, encounters 1-14 |
| omen-wave-Server.log | 23fcb0392f13e138bb272564316c7851 | f44ed109c4 boot, pulls 12-14; Implosion 196277/196278 debug lines |
| omen-wave-DmgCalc.log | 356cd789d8b741e94e112cbb92b13e79 | same boot; `Logger.spells.dmgcalc` |
| Bots.log | a5f0d546c9a37ff70418806533bd0c21 | omen boot |
| Bots.log.2026-12-15_06-41-12 | 9815067d60bb72fefeb6a0c2ed32fe7a | final boot (pulls 7-11) |
| Bots.log.2026-12-15_06-31-25 | d5246cf50915735953efbbc3f4e4d39b | after boot (pulls 4-6) |
| Bots.log.2026-12-15_06-22-28 | f63b176e0c7a8f5ba213b369843cd556 | before boot (pulls 1-3) |
| Bots.log.2026-12-15_06-09-04 | fdd7c17291b072b2e1aba173a55f39f0 | first boot, no bots |
