# i1903cz: gather size by every member's survival, per-entry incoming, the damage curve apart from the draw (item 1903)

Base: bots 52548543a1a (i1903cx landed), linear. Staging: `../i1903cx/den-key24.stage` / `den-key2.stage` as is, fresh
suffixes, no GM command. Readers: `capacity2.py DB RUN` (decisions with every member's projection and outcome, wipes, killers
by role, projected against measured survival, projection error, the learned model, the entry rows), `effigy.py DB RUN` (the
first Starvation Effigy), `stand.py` (i1903cy's first-stand reader, copied), `seed_incoming.py` (the seed rows).

| set | run_id | build | parties | window |
|---|---|---|---|---|
| `run4-capacity.md` | 4 | 91b27efc4fc (first seeds) | va-vi +24, vj +2 | ~5 min, calibration (cut by the reseed) |
| `run5-capacity.md`, `run5-effigy.md`, `run5-stand.txt` | 5 | 30e123973fa (seeds from run 4) | wa-wi +24, wj +2 | ~15 min (cut by the Effigy build) |
| `run7-capacity.md`, `run7-effigy.md`, `run7-stand.txt` | 7 | c4a84280941 (+ summoner drawn last at the stand) | waves B ya-yi, yj and C za-zi, zj, concurrent (one build) | 30 min |

## Design as built

- **Incoming per creature entry and key level**: `characters.bot_gather_incoming` (entry, key_level, source, tank_dps,
  other_dps, weight_s). Seed rows (`source` = `wcl:Rq8vjW6TXLaMwYPA#1`, `seed-incoming.md`) from the reference's
  DamageTaken/Friendlies per source entry over its creature-seconds (a summon counted to its summoner). The server tallies
  every creature hit on a member (`BotHealPredict::OnEnemyDamage` -> `BotGatherCapacity::NoteIncoming`, a summon credited to
  its summoner), counts each entry's creature-seconds fighting, and at a fight's end blends the entry's row (weight cap 600
  creature-s; shared by every party, written back as `source` = 'learned'; a key without a row reads the nearest key's scaled
  by `ChallengeModeRun::GetLevelMultiplier`). Rows `Group.pull.capacity result=incoming`.
- **Survival of every member**: per candidate, raw tank and non-tank incoming = Σ creatures' rows; a member's incoming =
  BURST 1.3 × reach × raw (× its learned share of the non-tank incoming); reach (health lost over the rows' projection: the
  tank's Stagger and absorbs) learned per party. Party healing received (learned under pressure, else only upward; seed the
  healer's `BotOutputModel` healing rate + 12% of the tank's maximum health), spread by incoming; the healer's mana
  (`ManaSpentPerSec`/`ManaRegenPerSec`) cuts its part to the regeneration share once spent; the pool is the member's
  maximum health plus what its ready defensive cooldowns prevent (self `SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN`, cooldown >= 30 s,
  off cooldown). Pass: kill time × 1.5 <= every member's survival.
- **Damage**: kill time = learned draw (first creature fighting to 80% of the gather within 8 yd of the tank) + a stepped
  fight with `D(n) = seed × M × n^a`; M and a fitted (weighted least squares on the logs, seed curve as prior) to the
  party's damage per stacked creature count, from stacked seconds only.
- **Forced**: when the head's pack fails, the decision row says `reason=forced`, `forced=1`.
- **Dropped `Party` stand**: `BotPullApproachOrders::ClearStandSpot` looks for the nearest point round the stand (then the
  puller's start) that no creature outside the pack reaches with its aggro radius + party spread (`stand_moved` /
  `stand_dropped` rows).
- **Summoner (Spirit of Hunger -> Starvation Effigy)**: a gather creature that `SummonsKillFirst` is drawn last; a stand
  farther than 20 yd from it (or none) moves to the clear spot nearest it, at least 8 yd off (`stand_summoner` rows); the
  stand lane's `stack_immobile` then anchors on the Effigy.

## Results against i1903cx waves 4-5 (+24, 30 min from each key start)

| | cx wave 4 (9) | cx wave 5 (9) | cz waves B+C (run 7, 18) |
|---|---|---|---|
| wipes per party, mean (median, max) | 2.0 (2, 2) | 1.22 (1, 2) | 1.22 (1, 3) |
| where (route pull: wipes) | 1: 2, 4: 3, 11: 8, 12: 1 | 1: 2, 5: 1, 10: 3, 11: 5 | 1: 2, 2: 2, 4: 2, 10: 1, 11: 12, 12: 1 |
| first gather | 8 (1,2,3,6,8): 6 kill / 2 wipe | 9 (1-4, 8.1): 7 / 2 | 4 (1, 2) in 16, 2 in 2: 17 kill / 1 reset |
| route pull at 30 min | 12 (8 of 9) | 12 (9 of 9) | 12 (18 of 18) |
| The Hoardmonger (+24) | none | none | none |
| +2 copy | 17/17, Hoardmonger 485 s | 17/17, 444 s | 17/17 both, Hoardmonger 425 / 430 s, every decision `full` |

Deaths in run 7 by role (18 parties, 30 min): Arms 61, Outlaw 38, Feral 37, Restoration 22, Brewmaster 22; killers Spirit of
Hunger 113 of 180, Territorial Matriarch 28, Keen-Eyed Striker 15. The wipes are no longer the tank (12 wipe decisions: the
tank lived in all 12 to the end of the fight at 34% median; damage dealers 33 of 36 and the healer 12 of 12 died).

Projected against measured survival (run 7, closed decisions, `run7-capacity.md`): in wipes, 29 of the 33 damage-dealer deaths
and 10 of the 12 healer deaths were members the projection named short (survival < kill × 1.5: these were `forced` decisions);
4 died with an infinite projection. In kills, 20 of 327 damage-dealer member-decisions died (6 named short, 3 infinite), no
tank or healer.

The Spirit of Hunger pack (route pull 11) now fails the gate: `3:84/32d-`, `3:79/13d-`, ... (projected survival 12-96 s
against kill ~80 s, the weakest a damage dealer or the tank) and is taken `forced` (it is one pack: the head's minimum).
Its learned row: 108.9k a creature-second on the tank, 136.6k on the others (seed 163.5k / 153.7k). Of route pull 11's forced
decisions 7 wiped, 2 reset and the rest killed in 85-244 s against ~80 s projected.

Projection error (run 7, +24 kills, measured / projected): kill time 0.84 (0.50-3.01), draw 7.0 s measured against 12.9 s
projected (median), damage over the whole fight 0.64 (the projection is the stacked rate). Learned per party: M 1.26-1.72,
a 0.39-0.67, tank reach 0.30-0.52, other reach 0.92-1.68, party healing 160-264k a second.

## The first Starvation Effigy (`run5-effigy.md`, `run7-effigy.md`)

| | reference | run 5 (before) | run 7 (after) |
|---|---|---|---|
| +24: first melee hit after summon / tank to hitter / time to die (median) | +4.7 s from the stand, 7.8 yd, 12.7 s | 0.1 s, 6.5 yd, 9.8 s (9 of 9 died) | 0.3 s, 3.8 yd, 11.2 s (18 of 18) |
| +2 full gather | - | wj: 45.4 s, 9.7 yd, 47.2 s | yj 0.1 s, 8.7 yd, 1.9 s; zj 0.3 s, 9.3 yd, 6.3 s |

At +24 the trimmed gathers fight route pull 7's Spirit of Hunger in a small pull of its own, so its Effigy already appears
beside the tank; the summoner rule fires in the full gathers (the +2 copies: `stand_summoner` 8 yd from the Spirit, 61-85
yd from the guide stand). The tank-to-hitter distance is a proxy (a melee hit lands within ~5 yd of the Effigy).

## Still open

- **The head's minimum is one pack**: Spirit of Hunger's 3-creature pack (route pull 11) and route pull 4's cluster linked
  to 5, 6, 8 within the assistance radius (10-12 creatures, projected survival 5-8 s) are taken `forced`; they hold most of
  the remaining wipes. Splitting needs crowd control or lust/defensives held for a forced pull; not built.
- The first gather is now 4 creatures (route pulls 1, 2): 6 fails on the tank (18-21 s projected). Parties reach route pull
  10-11 by 7-10 min, as fast as cx's larger gathers.
- Spirit of Hunger's Feast of Misery 1238725: same per hit as the reference (218k against 225k) but ours land ~400 hits per
  party in cx wave 5 against 47 per Spirit in the reference (casts not kicked, longer fights).
- The +24 Hoardmonger: no party reached it in 30 min.
