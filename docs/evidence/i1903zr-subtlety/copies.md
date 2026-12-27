# From which value the copies take their share

Read from the log's events: `amt` is the damage dealt, `um` the unmitigated amount (before the target's armor and debuffs, without the critical bonus).

| copy | share, in the log | taken from | target's modifiers | mastery | ours |
|---|---|---|---|---|---|
| Shadow Blades 279043 | 0.2 x `amt` of a Shadow hit, 0.2376 x `amt` of a Physical one (0.2 x 1.08 x 1.10) | damage dealt | the source's, none again (`amt` = `um` in all 4,130) | the source's | same, plus 0.1 of the attack power: corrected |
| Lingering Shadow 386081 | stacks % x `amt` x 1 or 1.188; 0.6 of it for finishers (class set) | damage dealt | the source's, none again | the source's | same; clone of Backstab missing: corrected |
| Goremaw's Bite echo 1309309 | sum of 0.2 x or 0.2376 x `amt`, split evenly over the bleeding | damage dealt | the source's, none again | the source's | the armor was taken out first, 1.21 times too much on Physical hits: corrected |
| Nimble Flurry 459497 | 0.5 x `um` x critical bonus, x 1.2 in Shadow Blades | before armor and Fazed | armor and Fazed of the enemy it strikes | the source's | same |
| Shadowed Finishers 328082, 319190, 46224x | 0.3 x 1.188 x the finisher's own coefficient | own hit, own critical roll | own | own modifier, once | same |
| Shadow Clones 1269xxx | 0.5 x 1.188 x 1.15 x 1.15 | own hit | own | own modifier, once | same |
| clone of Coup de Grace | 1.301 times that per point: 597 clones of ten logs (median 1.020 to the strike, 799 of Eviscerate 0.784), the same without Find Weakness (11) | own hit | own | once | the factor 1.3 stays: no source names it |
| Secret Technique 280720 / 282449 / 1269560 on the others | 0.5 with sqrt(5 / n) / 0.5 / 1 with sqrt(5 / n) of the main target | own hit | own | once | same |

The echo's order, exact to the last digit in a pack: 10,819 = 0.2376 x the first hit 45,538; next 207,060 = 0.2376 x the 16 other hits + 0.2 x the first clone hit. It goes out at the first hit of a strike and never within 100 ms of
the last one (218 cases), always from 230 ms on (180 cases): Shadowed Finishers' part and the second clone of Secret Technique only add to it.
