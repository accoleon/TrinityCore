# i969-resist raw windows

Raw output kept outside the tree, under `stacks/evidence-archive-2026-11-12/docs/evidence/i969-resist/`:

| file | md5 | what |
|---|---|---|
| bots-zomlock-window.log | de0713ae318444dc7c18e3c81c5b6699 | every Bots.log line naming Zomlocka/Zomlockb (baseline build 27abd29344, then the same build with `Bot.Debug.SpellHits = 1`) and Zomlockc/Zomlockd (fixed build b7194a61ab), across the three Bots.log files of the slice |
| bots-events.sqlite | 1ff372386b8d6c8b5e93aebaa34825a4 | the slice's bot event log (`Combat.death.died`, `Combat.rotation.fight_end`, `Guide.quest.turned_in`) |
| baseline-died.txt | 68a2a5eb161cfac818b372643f871e20 | the baseline `Combat.death.died` rows (name, time UTC, killer_entry, killer_level, killer_raw_level, killer_max_hp, bot_max_hp, attackers, step); copied into this set |

Baseline (Zomlocka, Zomlockb): Shadow Bolt 686 on Mindless Zombie 1501 = 76 hits amount 0 (resisted 31 or 62), 22 hits amount 4 resisted 27, 4 hits amount 7 resisted 55, 0 unresisted; 5 deaths each at guide step 15 (talk Valdred Moray, quest 24960); fights 47-56 s.
Fixed (Zomlockc, Zomlockd): 57 Shadow Bolt hits on 1501, 0 with amount 0, 18 unresisted; 0 deaths; every 1501 fight won in 4-8 s ending at >= 91% hp; both turned in 24960 to Caretaker Caice 2307 (acceptance.check).
