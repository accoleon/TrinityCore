# i1903jb: merge round G and party run 9 (item 1903, Den of Nalorakk, map 2825, Mythic+)

## Merge round G

Base d9c5cde8033 (slice/i1903it with slice/i1903iv).

| commit | what | conflicts |
|---|---|---|
| f603d637186 | slice/i1903iu 3e7558be2fa | none |
| abb2bde6bb2 | `BotGateOrders::CarryOutUse`: i1903iv's walk to the member's own spawn, restored | - |
| 130434f8b26 | the two SQL files of slice/i1903ir 25f0a1c888a, renamed `2026_12_22_02_{world..tender_pair,characters..route_pull_15}.sql` | - |

**d9c5cde8033's resolution.** Against an automatic merge of its parents (which conflicts only in two header comments) it also removes
i1903iv's `else if (live && !held && ...)` walk to the own spawn. i1903io's named spawn (`PlanHop::SpawnId`) already walks to the creature
within 100 yd and to the spawn's position beyond, so the removal changes no target; abb2bde6bb2 puts the walk back so that both are there.

**Shared files of the iu merge** (`BotAITargetOrders.cpp`, `BotPullApproachOrders.{cpp,h}`, `BotPullChainRules.h` and its test): read; i1903iu's
prison ranks (tank -2, healer -1) stand above the kill-first and summoner ranks of the other side. No rule of one side had to be chosen over the other.

Checks: `merge-checks.txt` (offline tests, rotation tests, DSL verifiers, teardown, event-log schema, migration check, boot, SQL read back).
Tender 11000591 has spawnDifficulties 1,2,205 (not 8, not 23); keystone route pull 15 names 11000566; route pull 13 has one Tender (11000592).

The repository's root Den of Nalorakk guide needs the two edits of `docs/evidence/i1903ir/den-of-nalorakk.guide.diff.txt` (slice/i1903ir) at landing.

## Party run 9

`party-run-9/README.md`: 0 of 12 keys finished. Held: no walk to Berry Bush 11000480, no refused `gate.use`, no wipe in the gathers of route pulls 16-21
at +20, one Tender at route pull 13. Not held: The Hoardmonger at +20 (591 s, expected about 540). Worse: the healer dies at the second gather in 3 parties.
