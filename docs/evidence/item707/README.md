# item707 - Demon Hunter Starter heads past 40077 (slice-707)

Fixed build: slice/slice-707 @ 71cac206a9. Acceptance: `observe slice-707 check docs/evidence/item707/acceptance.check`
-> `acceptance.check.out` (49 passed, 0 failed). Staging per head: a fresh DH bot (`.bots create <n> 4 12`, mode staged),
prerequisites rewarded by `.bots quest <n> reward`, `.bots teleport <n> creature <giver>`, `.bots guide stage <n> <step>`.

| head | bot (guid) | build | proof |
|---|---|---|---|
| 38766 | Overthree (43) | 6 | accepted from Jace 93759, killed Beliash 93221 (npc_doom_commander_beliash -> 106003), turned in to Kayn, 38813 accepted and rewarded. Staged by `.bots teleport Overthree creature 93221` after the accept: two earlier bots stopped on a walk hop to Beliash (Blockers). |
| 39050 | Rituc (49) | 7 | Nether Crucible use -> 198253 -> 188539 -> 189767 -> scene 1061 SmartScene credit 100722; the step waited 12 s for it, no by-entry fallback line; turned in to Jace |
| 40378 | Ashfour (50) | 7 | Ashtongue Legion Gateway Activator 241751 (guide names 241757) -> 88872; scene 1053 `SEEFELSABERCREDIT` -> 101534; felsaber spellclick 200255 -> 101518; Allari area trigger -> 94410; turned in to 94410 |
| 40051 | Felsece (47) / Felsecd (46) / Felsecc (45) | 6 | Tome of Fel Secrets 245112 -> 194938 -> PlayerChoice 231; picks 581 -> 479, 577 -> 478, 1480 -> 478 (then spec 1480 taken); 39518 / 39517 rewarded |
| 39515 / 39516 | Felsece / Felsecd, Felsecc | 6 | accepted from Kayn 93127, 5 'taught' credits each through the NPCs' gossip options (SmartAI invoker cast), turned in; other branch never in the log, no ledger/stop row |
| 39663 | Felsece, Felsecd, Felsecc | 6 | accepted from Kayn, Izal Whitemoon gossip 18776 -> 192136 -> credit 96653 |
| 26228 (regression) | Westy (44) | 6/7 | use:57761 scripted event ended on vehicle_exit, turned in |

Counterfactual (unfixed data): `counterfactual-ledger.txt` - the live ledger rows the slice DB carries from the template
(2026-10-14): 38766 prereq_missing, 38813/39050 quest_declined, 39515/39516/39663 accept_refused ("no creature_queststarter
row"), 40378 objective_no_credit. On the first slice build Ashtar (35) stopped at 40378 with objective_no_credit (the click
named 241757, which is not spawned at the Ashtongue gateway) - Bots.log.build4.
