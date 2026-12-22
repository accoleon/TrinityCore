# i1903mi: the Guardian Druid's open effects, Moonfire's ticks and the rotation against five logs

Base 58201c1d470. Logs: the Guardians of YPxmLq9wt4nN1T3J#2 (+20), KdxzMVGT7PgJZ4LW#4 (+22), 8AfJQyt2FxjqMhZD#1 (+23), 1gtpwxF3DGCTaXhP#10 (+24) and
g1yVTahJpmx7ndZk#33 (+25), all Elune's Chosen; "before" is the final window of `i1903lv`. After the code three short staged windows on dummies and
Thornclaw Gatherers (241813), one or two bots each; no party.

## Effects

| effect | before | after | log |
|---|---|---|---|
| Moonfire tick / hit on the same enemy | 0.86 (coefficients 0.868) | 1.129 (34 pairs) | 1.129 to 1.134 |
| Galactic Guardian 213708: strong hits of a cast at two enemies | 1 | 2 | 2 (502 of 503 casts) |
| Free Moonfire of 203964: enemies hit | 1 | 2 | 2 in 80 to 87 % |
| Feral Frenzy 274838 of Heart of the Wild: tick / hit | 2.6 | 7.5 (one use, medians) | 8.4 to 8.8 |
| Heart of the Wild in Cat Form | never cast | cast, bear again after 1.1 s | 4 or 5 uses a run |

- **Moonfire's tick.** Every Guardian ticks for 1.30 of the data, also the Druid of the Claw of YrXcwT3CxzbGtPQg#6 (1.126), so it is no hero talent.
  Balance (0.868 to 0.871) and Restoration (0.871) follow the data: the core's periodic code is right and no other class shares the cause. Neither the
  client data nor its hotfix caches (builds 71423, 71586) nor SimulationCraft names the 30 %; the log decides. `moonfire-tick.txt`.
- **Rage.** Each Moonfire cast by 8921 under Galactic Guardian gives 8 Rage, so the second enemy's was missing too. `log-rage.txt`.
- **Feral Frenzy.** The multiplier was put on after the amount was calculated; the bleed is a rolling periodic, so each strike carried over the
  damage of the ones before without it.

## Rotation, casts a minute (`log-rotation.txt`, `log-sequence.txt`, `windows.txt`)

| in Incarnation, 5 to 9 enemies | log | before | after |
|---|---|---|---|
| Thrash | 24.5 | 17.9 | 23.6 |
| Mangle | 14.0 | 6.7 | 16.4 |
| Moonfire | 6.9 | 5.6 | 3.6 |
| Ironfur | 33.1 | 17.4 | 30.9 |
| Frenzied Regeneration | 3.6 | 16.8 | 1.8 |

Outside Incarnation, 5 to 9 enemies, log / before / after: Thrash 12.2 / 13.6 / 13.2, Mangle 8.7 / 8.5 / 11.3, Moonfire 19.8 / 21.6 / 17.0, Ironfur
25.2 / 19.5 / 30.2, Frenzied Regeneration 3.3 / 4.7 / 7.5. "After" is one bot for 65 s without a healer, half of it in Incarnation: a direction, not a rate.

- Frenzied Regeneration has no recharge in Incarnation and costs a global cooldown; ours was cast each time it ran out, in place of Thrash and Mangle.
  The logs cast it at 95 % health or more in 51 %, 80 to 95 in 27 %, 60 to 80 in 20 %. Now below 65 % at once, else in a free global cooldown.
- Galactic Guardian's Moonfire stood before Mangle; the logs alternate Thrash and Mangle through Incarnation (after Thrash: Mangle 52 to 67 %).
- Ironfur's rows are right: 61 % of the logs' casts are at 40 to 60 Rage. The Rage was missing. Its stacks by seconds into a gather in the logs: 1.7 at
  6 to 10, 3.0 at 15 to 20, 4.0 at 20 to 30, 4.7 at 30 to 45 (`log-ironfur-gather.txt`); ours 2.7 before and 4.6 after, over a whole window from casts.
- Maul 0.5 to 0.7 a minute (one log 2.4), 57 % under Dream Conduit: no change. Raze is in no logged build.

## Open

- Verdant Heart 301768, Natural Recovery 377796, Frenzied Regeneration's tick (9.6 against 9.9 %), Rune of Critical Mass 1325140, the speed rune
  1287978: healing taken and gear, in work elsewhere; not touched.
- Rite of the Hash'ey 1297652 was called open wrongly: `spell_item_rite_of_the_hashey` handles 1297654 and Halazzi's Rite 1297663 is on the bot in window 2. It is listed there with the amount 0, so its rating is still to be
  checked (gear, in work elsewhere). Empowered Hex of
  Leeching's heal 1242760 comes only from a kill outdoors in a Midnight zone: nothing to do in a dungeon.
- Wild Charge 16979: the walk code casts it for a tank on its way to its victim from 8 yd on (`BotAIEncounterWalk.cpp`); no row added. Not seen cast here.
  The logs: 0.04 to 0.69 a minute, mostly 8 to 25 yd.
- Feral Frenzy's tick is still a tenth below the logs' share of its hit; one use of five hits was read.
- Feral druids share 274838's bleed script; their own Feral Frenzy keeps the multiplier 1 and was not staged.
