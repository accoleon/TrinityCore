# Raw windows of i1411-b

The worldserver Server.log of each bargain's boot, copied at the end of the boot (each boot ran with its own MythicPlus.Affixes):

| bargain | boot binary | MythicPlus.Affixes | path | md5 |
|---|---|---|---|---|
| Ascendant (148) | 2c5b85562ea6+ (the uncommitted change is fdb21e200c, the NullCreatureAI script id) | "148 9 0 0" | stacks/evidence-archive-2026-12-07/docs/evidence/i1411-b/server-ascendant.log | 513da9314fd406a8bc171287f4d6bf18 |
| Voidbound (158) | fdb21e200cb9 | "158 9 0 0" | stacks/evidence-archive-2026-12-07/docs/evidence/i1411-b/server-voidbound.log | 313bdcae9b7284ce3f7c336501b32144 |
| Devour (160) | 138843a4b71a | "160 9 0 0" | stacks/evidence-archive-2026-12-07/docs/evidence/i1411-b/server-devour.log | 78cffb9b4faab7ae84998936351d095d |

run-b-<bargain>.txt is `observe slice-i1411b check --since-boot run-b.check` at the end of that boot.
Order per boot: setup-party.test (first boot only), start-plus7.test, a .go to -941 2551 833.1 1762, start-plus7-font.test, <bargain>.test, then a new run (start-plus7.test, the .go, start-plus7-font.test) and <bargain>-reset.test.
