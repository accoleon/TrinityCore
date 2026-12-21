# i1903cr: damage dealers' first 15 s at the first stand, ability by ability (item 1903)

Base: bots e8281b309cb (i1903cp and i1903cs landed), linear. Staging: i1903co's `den-key24.stage` / `den-key2.stage` as is,
fresh suffixes, 18 +24 parties and two +2 copies per wave, both waves 26 min, no GM command. Reference: mplus-ref 26582959
(Rq8vjW6TXLaMwYPA#1, +24). Tables: `mplus-compare audit|census|gather --ref 26582959 --window gather:1 --after 15 --level 24`,
i1903cp's `kills.py`, i1903co's `route.py`, `reach.py` (melee damage dealers' casts in melee reach from the stand to +15 s).
Waves ran one after the other because they are different builds: wave A on the first fix commit before the rebase, wave B
on the rebased tip with the Rake pick fix and i1903cs (Lustrous Gleam ends with Liquid Luster).

## Changes

- **Outlaw, Restless Blades 79096**: Triple Threat 1214935 / Jackpot 1214937 EFFECT_3 (+30% to Restless Blades, no class
  mask, so the core never applied it) now raises the per combo point reduction (SimulationCraft `trigger_restless_blades`).
  Ace Up Your Sleeve's roll counts a supercharged combo point's bonus (SimulationCraft rolls on `total_cp`).
- **Rip 1079** (`spell_dru_rip::CalculateAmount`): the WotLK `AP x combo points %` term is gone; combo points only lengthen Rip.
- **Feral Double-Clawed Rake**: the spread Rake runs before Swipe inside Incarnation and on Clearcasting too (SimulationCraft
  aoe_builder: the Rake line precedes both Swipe lines), at 5 yd; `enemy_without_my_aura` picks the nearest unit without the
  aura, not the first in grid order (wave A: 234 spread Rakes failed their own range at an 8 yd pick and fell through to Swipe).
- **Arms**: Execute on a pack enemy in melee reach inside its execute phase (20%, 35% with Massacre) when the target is not.

## Between the Eyes: the retail mechanic is already ours; the gap is finishers and the Outlaw's late arrival

The reference's 0.8 s Between the Eyes chain is Ace Up Your Sleeve 381828 (rank 2: 3% x 2 per combo point via
TraitDefinitionEffectPoints curve 92463, grants 4 combo points and resets the cooldown) plus Gravedigger 1265863's free reset
and Restless Blades. Reference over the fight: 293 casts, 106 Ace energizes (36%), 39 Gravedigger energizes (13%). Ours
(wave B Server.log debug lines, first ~10 min): 392 casts, 178 Ace resets (45%), 41 Gravedigger (10.5%). No hero talent, tier
set or Roll the Bones buff resets it (SimulationCraft midnight `sc_rogue.cpp`: only Ace, Gravedigger, Preparation reset;
Restless Blades reduces). The stand-window gap is the finisher rate: ours 10.6-12.3 Between the Eyes + 0.8-2.7 Dispatch a
minute against the reference's 25.4 + Coup de Grace; Blade Flurry (the Deft Maneuvers builder) 5.6-6.5 against 13.3.
The Outlaw is the party's gather tagger: in 9 of 16 wave A parties it was still tagging after the stand (party ye:
`tag_done` at stand +3.4 s 37.7 yd from the stand, Territorial Matriarch and Curious Yearlings tagged at +1.4/+2.4 s, then a
51 yd Sprint back), first melee cast median +7.5 s (Feral +2.2, Arms +1.5), 56% of its casts in melee reach. The tag list is
built in `BotPullApproachOrders.cpp:950` (`run.Chain.Tags`), the sibling run's file: not changed here.

## Creature health is the reference's

Max hit points per entry, ours (largest `hp_from` at +24) against the reference positions' `maxHitPoints`: Spirit of Hunger
40.77M / 40.75M, Territorial Matriarch 31.26M / 31.24M, Thornclaw Gatherer 27.18M / 27.17M, Keen-Eyed Striker and Earthwhisper
Tender 24.46M / 24.45M, Curious Yearling 6.52M / 6.52M, Starvation Effigy 3.53M / 3.53M (ratio 1.0005). The pack is not
tougher than retail; per-hit damage against the reference differs per ability (Blade Flurry 0.89, Main Gauche 0.80, Bladestorm
1.31), no uniform damage-taken factor.

## First 15 s at the stand (pooled +24 parties)

| | reference | i1903cp after | wave A | wave B |
|---|---|---|---|---|
| party damage /in-combat s, of the reference | 6.30M | 0.59 | 0.57 | 0.61 |
| Feral | 2.49M | 0.55 | 0.53 | 0.58 |
| Arms | 1.48M | 0.66 | 0.74 | 0.68 |
| Outlaw | 1.51M | 0.52 | 0.39 | 0.59 |
| Brewmaster | 738k | 0.67 | 0.62 | 0.58 |
| Outlaw Between the Eyes cpm (census) | 26.7 | 8.96 | 10.6 | 12.3 |
| Feral Rake cpm | 16.7 | 6.96 (audit) | 8.13 | 13.3 |
| Feral Swipe cpm | 3.33 | 12.4 (audit) | 12.7 | 5.63 |
| Feral Primal Wrath cpm | 6.67 | 8.26 (audit) | 7.71 | 8.13 |
| Arms Execute 281000 cpm | 13.3 | 9.50 (audit) | 9.38 | 7.92 |
| Outlaw first melee cast after the stand, median | - | 7.9 s | 7.5 s | 3.2 s |
| creatures killed by stand +15 / +30 s (median, of 17) | 17 by ~+60 | 0.5 / 4 | 0 / 4 | 0 / 3.5 |
| members alive at stand +15 / +30 / +60 s, mean | - | 4.44 / 3.11 / 0.67 | 4.69 / 3.94 / 0.31 | 4.50 / 1.81 / 0.31 |
| route pull 10 reached | - | 11/18 (README) | 18/18 | 17/18 |
| first wipe at route pull 1 | - | 18/18 | 18/18 | 17/18 |

Rip: ours median per tick (debug line, with damage done bonuses, no crit) 20.8k wave A, 18.6k wave B against the reference's
non-crit median 22.5k.

## i1903cp's route pull 10 "17/18 -> 11/18"

Not reproduced on its own final archive: run 5 (i1903cp after) reaches route pull 10 in 15/18 +24 parties (median 9.4 min
after the key) against run 4's 18/18 (median 10.1 min); the three short ones are a second wipe at 6.5 and 9.6 min and one
party held after its 1.1 min wipe. Here 18/18 (wave A) and 17/18 (wave B, one party held after a 1.1 min wipe).

## Still open (ranked by the audit's lost damage)

- The first stand still wipes (17-18/18); 0 creatures dead by +15 s.
- Outlaw: the tagger's late arrival (above), then the finisher rate (Blade Flurry 0.42 of the reference's casts).
- Brewmaster 0.58-0.62 and the stand survival (+30 s 1.81-3.94 members): the sibling run's area.
- Arms Execute 7.9-9.4 against 13.3: our Executes land on the tank's target (Thornclaw Gatherer 602, Spirit of Hunger 184 in
  wave A); the reference single-targets the Spirit of Hunger.

## Files

`waveA/`, `waveB/`: audit, census, gather (gather:1, +15 s), kills, route, reach. `reach.py`. `RAW-WINDOWS.md`.
