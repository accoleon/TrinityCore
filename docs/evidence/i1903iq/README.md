# The Hoardmonger 241812, +24: soaks, cures and group cooldowns against the throws and the bellow

Change ec9160f790c against the base b8f53e89ca8. Eight pulls a side, one wave each: counts, not rates.

## Result (`tables/outcome.txt`, `readers/outcome.py`)

| | base | change |
|---|---|---|
| kills | 6 of 8 | 8 of 8 |
| deaths | 16 | 5 |
| bellow, with spores / without | 7 / 0 | 4 / 0 |
| throw 1234734, with spores / without | 3 / 3 | 0 / 0 |
| cone 1235129 | 0 | 0 |
| other | 3 (Toxic Spores ticks, one Tank with Putrid Burst) | 1 (Toxic Spores tick) |
| members with spores on at the bellow, bellows 2-5 | 19 of 156 | 4 of 160 |
| the same, bellows 6 and later | 36 of 71 | 23 of 67 |
| bursts | 3, all with at most three members alive | 0 |
| steps Tank / Healer / Arms / Outlaw / Feral | 45 / 14 / 16 / 14 / 10 % | 49 / 14 / 10 / 15 / 11 % |
| the same in the reference (42 steps) | 64 / 31 / 5 / 0 / 0 % | |
| cure of the Tank's spores, after its first stack | 0.7 s | 6.4 s |
| cure of Arms, Outlaw, Feral | 3.5, 3.1, 4.5 s | 1.0, 1.0, 0.8 s |
| raid cooldown at bellows 2 to 7 | 7, 8, 1, 7, 8 of 8, 3 of 7 | 5, 8, 5, 6, 8 of 8, 2 of 6 |
| Tank health: median; readings under 0.35 | 0.98; 0.5 % | 0.98; 0.3 % |
| cone 1235129 hits on others; its ground 1235405 | 0; 37 ticks | 0; 33 ticks |
| damage a second, whole pull / first 120 s | 788k / 875k | 833k / 836k |

- One base party (qh) was put at the boss before its keystone ran; its 22 s pull is left out and a ninth party (qi) opened about six minutes after the others.
- The waves do not separate the parts of the change (tank and others, cures, boss stand). The replay below holds the first two only.
- `group_deadly` gave no order to any party during a counted pull, on either side: its correction is not shown by the waves.
- The first 120 s lose 4 % of damage (Outlaw 251k to 228k); eight pulls do not tell whether that is the change.
- The Tank's share of the steps stays under the reference's.

## What the references do (`tables/reference-boss.txt`, `tables/reference-steps.txt`)

Five Mythic+ logs, 27 whole Spoiled Supplies 1234233.
- The boss first moves 9.9 to 11.3 s after the cast. Ours moved from about 6.6 s: `SuppliesStand` in `boss_the_hoardmonger.cpp`. Readings more than 1 yd from the spot at 8-10 s: base 64 of 64, change 10 of 49, of which one is a 1.8 yd settle and the others a leap to a pile (`tables/boss-stand.txt`).
- In 26582959 the Tank leaves the boss 2 to 6 s after the cast and is back at 3 to 14 s; it steps from +4 to +13 s, up to 4 stacks early and 8 in the fifth Supplies, down to 0.06 of its health. No Earthshatter or Bonespike Slam and no cone falls in that window, on live scripts either: the slam comes 27.5 s after Supplies, the last mushroom ends at 19.7 s. No rule for it is in the code.
- Cures there: Poison Cleansing Totem 383013 at +8.2 and +6.2 s; the Tank's own Detox 218164 6.8 and 11.1 s after its first stack, with 4 on it; Feral's Remove Corruption 2782 mostly on the Healer. Most runs of spores end 2 to 12 s before the bellow.
- Toxic Spores 1234846 ticks once as the first stack comes on; a further stack keeps the ticks' cadence. Ours does the same.

## The change

- `BotSoakPlanner`: a member's `Hits` are the bursts of throws and the next bellow. The Tank takes each circle on its way, up to 8 stacks, and one further on stays kept while another member could still reach it. The others go by cost, later when a hit is over that the touch would tick into. No circle is left out.
- `BotDispelPlanner`: the bearer whose stacks cost most at the coming hits is cured first (`HitRisk`). One that still collects circles gets no single cure while it has 45 % health and the next hit is over 2.5 s away.
- `group_deadly`: a cooldown the plan holds is spent only for a member at 15 % or less that dies of what ticks on it, and the order goes back to the plan (`held`) once nobody does.

## group_deadly in the recorded pulls (`tables/group-deadly-recorded.txt`, `tables/dips.txt`)

All 41 casts by `group_deadly` spent a cooldown the plan held. The lowest member had more than 25 % again at the cast in 28 of them, and nobody died within 6 s in any. The order came from a dip under 25 % with the burn still ticking and was cast 0.1 to 2.4 s later. Whether the party had lived without it cannot be read from those pulls. As a bound, members but the Tank that fell that low during a burn with no raid cooldown near: at 15-25 % 65 of 280 were dead within 4 s, at 15 % or less 32 of 51.

## Replay (`tables/replay.txt`, `readers/replay.sh`)

118 recorded pulls, three seeds; dealers and healer at 0 health. The base's model gives the recorded spore ticks in the throws (Tank 2.44 against 2.48, Healer 0.89 against 0.94).

| window | recorded | base | change |
|---|---|---|---|
| bellows 3-5 | 0.7 % | 1.3 % | 0.6 % |
| bellow 6 | 20.2 % | 24.1 % | 15.5 % |
| bellows 7, 8 | 20.6 % | 21.9 % | 21.1 % |
| throws before bellows 3-5 | 1.5 % | 1.7 % | 1.8 % |
| before bellow 6 | 0.5 % | 1.6 % | 0.9 % |
| before bellows 7, 8 | 8.8 % | 11.5 % | 8.3 % |

Bursts 0.17 and 0.22 a pull, nearly all with one member alive. RiskCost 3 to 24, RiskFloorPct 5 to 20, DamageDealerCost 0 and TankSoakStacks 6 move these by about a point at most.

## Checks

`checks.txt`. The regression test for an order given back to the plan was added after the waves; the server code is the one the change wave ran.
