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
| run2-prefix-boot.Server.log | 63d4994b7a55784ee5e5369ab89f0f5d | first boot of the goal-none build, on the state the first run left: Biadakelm (dead since the first run) refused the finder teleport Result 1 (L18028) and rolled out (L18029); Breidar refused Result 2 falling (L18040), kept (L18041) and entered (L18176) |
| run2-cycle1-incombat-boot.Server.log | 8a1bf4ffa0687aac7d5e072ed2134da5 | cycle 1: restart with the raid in combat (after Nek'zali pull 3); 0 `refused the teleport` lines |
| run2-cycle1-incombat-boot.Bots.log | 6e716d58b8213afc4a9d7f2569509a60 | boot stage entered 25 (L33), 202 ok (L36); re-stage after the 5 min soak: `in the finder already` (L2479-2482) |
| run2-cycle2-outofcombat-boot.Server.log | af67205d17665ec9ea4cc5631c17ff06 | cycle 2: restart out of combat (8 members read `in combat 0`); 0 `refused the teleport` lines |
| run2-cycle2-outofcombat-boot.Bots.log | 4b6178e09c71ed0dc0d8916819e3ee5a | boot stage entered 25 (L32), 202 ok (L35); re-stage: Belglarth talents for 103 on a bot the finder respecced to 105 (L2246), `in the finder already` (L2258-2261) |
| run2-goal-guide-trip-rows.tsv | 82ed5d2dc592102e91b1d4a57bddaf3d | goal_set / goal_applied / Guide step, quest, interact, cursor / Travel trip_open rows of the 25 bots, runs 9-12 of bots-events.sqlite |

The acceptance check is `restart-seat.check` in this set (`observe i1785 check --since-boot`).
