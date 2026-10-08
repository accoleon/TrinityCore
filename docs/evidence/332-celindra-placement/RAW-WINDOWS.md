# 332-celindra-placement - raw windows

Archived outside the tree under `stacks/evidence-archive-20261008-treedocs/docs/evidence/332-celindra-placement/`
(`stacks/*/` is git-ignored). Each row cites the archived file by repo-relative path and md5.

| window (as `README.md` names it) | archive path (repo-relative) | md5 | bytes |
|---|---|---|---|
| `in-world.png` (client up) | `stacks/evidence-archive-20261008-treedocs/docs/evidence/332-celindra-placement/20261008-152636-in-world.png` | `257ca1899790cb779375431d107b6a8b` | 1210438 |
| `celindra-interact-attempt.png` (1st attempt, seed/plaza) | `.../20261008-152912-celindra-interact-attempt.png` | `ff46f90f1993b3075c28fef846bb1203` | 1141173 |
| `celindra-after-interact.png` (target frame Celindra, no gossip) | `.../20261008-152943-celindra-after-interact.png` | `1662bfe37e73fed8c5c086a786da48a7` | 1130825 |
| `narinth-control-interact.png` (control at Narinth) | `.../20261008-153023-narinth-control-interact.png` | `c6c94e2476ee4d931ba4cfbd97f1bbf5` | 1130825 |
| `narinth-gossip-check.png` (control: `f` -> gossip shown) | `.../20261008-153044-narinth-gossip-check.png` | `9b483462007cece07e64ccef390edb0f` | 1109696 |
| `celindra-ledge-interact.png` (from the 71.55 ledge) | `.../20261008-153107-celindra-ledge-interact.png` | `ff629ca919178755d193eb5d81a0bfe5` | 1109696 |
| `celindra-gossip-options.png` (print NPC/TGT/N) | `.../20261008-153127-celindra-gossip-options.png` | `85d03b89ed386e370e86e954d4711cd2` | 1104067 |
| `celindra-gossip-fresh.png` (re-target + f) | `.../20261008-153159-celindra-gossip-fresh.png` | `657ac7aae1255eeeb8961c5f600f1855` | 1104067 |
| `celindra-gossip-overlay-off.png` (overlay off, still no gossip) | `.../20261008-153213-celindra-gossip-overlay-off.png` | `933603feebce939fa67c5b3367c04cbb` | 1246676 |
| `celindra-interact-overlayoff.png` (**"You need to be closer to interact with that target."**) | `.../20261008-153232-celindra-interact-overlayoff.png` | `bbee410d7bce6024c255e5e4c81d721c` | 1250521 |
| `at-go-creature.png` (`.go creature` GPS Z 71.762398) | `.../20261008-153312-at-go-creature.png` | `d229d1fe35d6ad9025d56f15ef591ea4` | 1301811 |
| `terrace-interact-celindra.png` (from the terrace at her x,y) | `.../20261008-153350-terrace-interact-celindra.png` | `28b0e30588b5c52f7b0e519dfdb46c36` | 1300679 |
| `ledge-distance-print.png` (D2 0 VIS true CLOSE true) | `.../20261008-153429-ledge-distance-print.png` | `0fcee472c2030442e91ed1b53eaaded0` | 1274796 |
| `ledge-gossip-open.png` (f -> ERR_TOO_FAR again) | `.../20261008-153440-ledge-gossip-open.png` | `da1ccda8b02cd94e75f31205fb739d6c` | 1278285 |
| `npc-info-celindra.png` + `...-tall.png` (`.npc info`: Position 8564.360352 -4817.120117 71.762398, NPC Flags 17, Hover) | `.../20261008-153519-npc-info-celindra.png` / `.../20261008-153543-npc-info-celindra-tall.png` | `2adc6aaf302ffee8682bea2d521c0f41` / `d61c84ffbf224d759a9f8d2cdc55d1e5` | 1260990 / 1300966 |
| `fix-gossip.png` (after the migration: interact on her x,y) | `.../20261008-153802-fix-gossip.png` | `6e4c3b609b0f493f04aa48fb37848893` | 1138411 |
| `fix-frame-nooverlay.png` (**trainer frame "Archmage Celindra" open**) | `.../20261008-153817-fix-frame-nooverlay.png` | `6c92ce435d8c0dad32e219b04a08e61a` | 1274584 |
| server `GM.log` (every command with the character position at that moment) | `.../GM.log` | `a34aee8a9662af052b968c4c0c954752` | 5608 |

The harness overlay is on by default after a launch (1180x300 TOOLTIP at TOPLEFT 4,-26); the shots
whose top-left is a dark dump band have it on, the ones with the world visible had `/wth overlay off`
issued first. The `f` presses used the INTERACTTARGET binding set in-session with
`SetBinding("F","INTERACTTARGET") SaveBindings(2)`.
