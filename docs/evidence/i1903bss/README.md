# i1903bss: the boss fights of Den of Nalorakk +22 against the logs (item 1903)

Input: the telemetry of the set zbl (14 keys, party letters aa-an; reference runs 24504698, 26218741, 27700909,
27915621). No server ran. Readers: `mplus-compare align` (`--on 244889|244100|246404`), `idle --window boss:244100|246404`,
and SELECTs on `event_row` (`Group.pull.leftover`, `.carry`, `.chain`, `Combat.controller.burst_window`,
`Combat.cooldown.cast`, `Items.consumable`), `creature_combat`, `creature_sample`.

## Loa Speaker Nanea (244889)

`boss_closed` names Nalorakk, who cannot be attacked until 25 s after her defeat; the rows are written while she is fought.
No pull of hers is refused. That wait stays.

| | log | ours |
|---|---|---|
| her fight, 27700909 | 73.9 s | ac 69.5, ag 73, ak 72.6 |
| her fight, 27915621 | 67.7 s | ad 87.4, ah 84.3, al 85.4 |
| her defeat to Nalorakk's first blow | 28 s | aa 51, ab 49, ac 48.5, ad 68, ag 44, ah 42, aj 46, ak 51, al 46, am 57 |

The seconds after her defeat: the tank is back at the stand 21-34 s after it, then waits for the pack to be inside the Vine
Door (`pack_waits` up to 12 s, `boss_door` up to 6 s) and for a member sent out to a caster (`member_to_caster`, then
`door_waits` 1-6 s). `creature_sample` has the pack's Stormbound Mystic at x 4946/4951/4943 as the door shuts (it stands at
x 4954.7) in ah, ab, ac, and at 4970/4975/4956 and farther in afterwards: creatures walk through the shut door.

Her longer fight in 27915621 (first 35 s: 23.0 M against 36.4 M), key ah: the priest casts Voidform 32 s and Power Infusion
30 s before her pull, on a Grizzled Warbringer at 2.9 M health, the rogue Kingsbane 25 s before it. `boss_near` counted only encounter
bosses' windows; hers is a stand window with the raid haste. The logged priest has Power Infusion and a potion at her pull.

## Sentinel of Winter (244100)

His health is the same on both sides (147.3 M). The 232 M against 302 M holds the pack carried into him, which is nearly dead
as ours pull him. The log strikes that pack 32 s before him, ours (s): aa 27, ab 34, ac 70, ad 38, ae 51, ag 90, ah 43, ai 30, aj 21,
ak 39, al 61, am 39.

| damage on him until the log's kill, M (ours/log) | |
|---|---|
| ac | Havoc 40.0/52.4, Subtlety 37.5/40.2, Arms 33.6/36.5, Guardian 17.3/12.3, Restoration 7.7/5.9 |
| ah | Assassination 38.1/46.1, Arms 43.4/38.1, Shadow 37.5/37.4, Guardian 21.4/17.8 |
| ae | Subtlety 42.8/46.4, Arms 35.0/39.1, Elemental 35.9/31.7, Blood 22.2/21.6 |
| aj | Feral 30.8/37.3, Outlaw 34.2/37.6, Arms 37.5/44.2 |

| idle share of combat, ours/log | 27700909 | 27915621 | 24504698 | 26218741 |
|---|---|---|---|---|
| Sentinel | Havoc .04/.07, Subtlety .04/.10, Arms .16/.13 | Shadow .14/.12, Assassination .15/.19, Arms .23/.18 | Subtlety .11/.10, Elemental .28/.18, Arms .20/.12 | Feral .13/.08, Outlaw .05/.05, Arms .22/.15 |
| Nalorakk | Havoc .11/.10, Subtlety .09/.13, Arms .08/.13 | Shadow .13/.19, Assassination .15/.16, Arms .15/.12 | Subtlety .05/.10, Elemental .10/.10, Arms .16/.12 | Feral .13/.12, Outlaw .02/.05, Arms .17/.14 |

Why the pull is late: ac's stand stayed open 30.3 s with the whole pack on the tank, which stood 12.8 yd off the stand point; ag waited
42 s in `boss_healer` while the healer's mana fell from 61 to 55 percent (need 64 falling to 55), ae about 15 s, ah about 9 s. Healers end the
Sentinel fights without deaths at 38-67 percent mana, over a reserve of 25.

## Nalorakk (246404)

No 10 s of his fight is without strikes. Damage on him per 10 s, log/ours, from his first blow:

| s | 0 | 10 | 20 | 30 | 40 | 50 | 60 | 70 | 80 | 90 | 100 | 110 | 120 | 130 | 140 | 150 | 160 | 170 | 180 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ac | 5/6 | 9/10 | 11/9 | 11/8 | 7/7 | 6/7 | 8/9 | 5/5 | 7/5 | 8/8 | 6/11 | 8/7 | 9/8 | 9/7 | 7/8 | 7/7 | 8/6 | 9/8 | 9/8 |
| ah | 3/3 | 10/9 | 11/11 | 8/6 | 7/6 | 5/6 | 6/7 | 5/7 | 7/5 | 6/6 | 5/5 | 6/5 | 5/6 | 7/6 | 8/8 | 10/10 | 8/8 | 7/7 | 7/7 |
| aj | 9/7 | 13/9 | 10/10 | 10/7 | 9/7 | 7/7 | 6/7 | 7/5 | 7/6 | 6/8 | 8/8 | 8/8 | 7/7 | 8/5 | 9/5 | 7/5 | 6/8 | 7/7 | 6/7 |

The gaps: 20-40 s in ac (Subtlety 8.0 M in the log, 2.4 M ours) and ag, whose rogue bursts in the first 20 s instead; 130-160 s in aj
(Arms 8.8 M in the log, 2.5 M ours).

## Checks

- Build: `./dev-loop.sh --stack i1903bss --build-only` of the code commit, green.
- `bot-state-teardown.py --ref`: 0 findings.
- The changed test files compiled on the host with a stand-in for `tc_catch2.h` (no Catch2 there): BotCarryRules 30, BotDungeonPrepRules 95,
  BotPullApproach 105, BotBurstPlan 79, BotPullChainRules 15 checks, 0 failed.
- No SQL changed. No server run shows the effect of the changes yet.
