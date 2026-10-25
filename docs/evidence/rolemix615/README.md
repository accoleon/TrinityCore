# rolemix615 - role-aware spec auto-assign + `.bots spec rebalance`

Slice `slice-rolemix615` (template 2026-10-23; roster 13, template differs from the live baseline:
priest Maddox L9 and monk Ander L7 on Initial, so the boot read is `roles T 0 / H 0 / D 4`).

Files: `rolemix615.check` (run `observe slice-rolemix615 check --since-boot`), `check-result.txt` (7/7 PASS),
`bots-log-extract.txt` (the took / load / talent lines of this boot).

## Step 2 arithmetic (deficit x5 = share5*(n+1) - 5*count; share5 T1 H1 D3; ties T>H>D)
| bot | class can fill | counts read | T | H | D | pick |
|---|---|---|---|---|---|---|
| Gerrick warrior | T,D | T0 H0 D4 n4 | 5 | - | -5 | tank |
| Barthilas paladin | T,H,D | T1 H0 D4 n5 | 1 | 6 | -2 | healer |
| Berniy hunter | D | T1 H1 D4 n6 | - | - | 1 | damage |
| Marius DK | T,D | T1 H1 D4 n6 | 2 | - | 1 | tank |
| Capp shaman | H,D | T2 H1 D5 n8 | - | 4 | 2 | healer |
| Galen DH | T,D | T2 H2 D5 n9 | 0 | - | 5 | damage |
| Ander monk (extra staging) | T,H,D | T2 H2 D6 n10 | 1 | 1 | 3 | damage |
Berniy and Marius ticked in the same map update and read the same counts (the reads are not serialized
across map workers); each line's own counts still give its pick. Galthis (druid, pinned feral): no `took` line.

## Step 3 (rebalance, online N = 8)
```
== dry
Ander L10 Monk: windwalker -> brewmaster (tank)
Rebalance dry run: 1 planned change(s); '.bots spec rebalance apply' applies them.
online roles before: T 1/H 2/D 5 of 8 (initial 2); after: T 2/H 2/D 4
== apply
Ander L10 Monk: windwalker -> brewmaster (tank) applied
Rebalance applied 1 of 1 planned change(s), 0 skipped.
online roles before: T 1/H 2/D 5 of 8 (initial 2); after: T 2/H 2/D 4
== dry2
Rebalance dry run: 0 planned change(s); '.bots spec rebalance apply' applies them.
online roles before: T 2/H 2/D 4 of 8 (initial 2); after: T 2/H 2/D 4
```
round(0.2*8) = 2 tanks, 2 healers: reached. Earlier runs with no tank-capable online damage bot printed
`unfilled: tank 1 (no idle candidates)`.

## Step 4
```
Bot 'Ander': specialization 'brewmaster' (268), rotation 'brewmaster'. ...
Bot 'Capp': specialization 'restoration' (264), rotation 'restoration'. ...
INFO Applied compiled talent selection to bot 'Ander' (spec 268, level 10).
INFO Applied compiled talent selection to bot 'Capp' (spec 264, level 10).
```
