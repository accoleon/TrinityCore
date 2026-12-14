# i1785 raw windows

Archived under `stacks/evidence-archive-2026-12-13/docs/evidence/i1785/` (md5):

| file | md5 | what |
|---|---|---|
| try1-boot.Server.log | 25383b49ea270c5df0db27a7203a4ef5 | first restart before the fix: 25 back online, none stopped |
| try2-boot.Server.log | cd2c05696c102e2a6ce500c9cd9a7458 | second restart before the fix (raid in combat): Biadakelm teleported out dead (L16397), refused the finder teleport (Result 1, L18055), rolled out (L18056) |
| raid25-pool-group-events.tsv | 6f5232e757bb81eef97af195e681e944 | Pool / Group / Guide.step.failed rows of the 25 bots from bots-events.sqlite, all boots; Biadakelm stop and logout L1841-1843 (`no_route` -> `Pool.park.parked` -> `Pool.logout` `route_stopped`); Treikrobrarl kept after the fix L4051-4053 (`Pool.hold.kept` `why staged`) |
| fix-restart1-boot.Server.log | 788a8f7111fe99fe214fc7d068a143ba | first restart after the fix; Kriabrell refused the finder teleport (Result 4, L18320) at the stage re-run |
| fix-restart1-boot.Bots.log | de73953a3fb4985b599457f9d68bfc51 | its stage lines: boot stage L33, re-run L310 (177 ok) |
| fix-restart2-boot.Server.log | 2bc1cdbc62a6df494820c5e3585464f5 | second restart after the fix; Reitris refused the finder teleport (Result 8, L18211) |
| fix-restart2-boot.Bots.log | 3e74a9d8c636da4d4cb5a2546ee06640 | its stage lines: re-run L293 (Reitris gear waited 120 s on spell 51852), L298 |

The acceptance check is `restart-seat.check` in this set (`observe i1785 check --since-boot`).
