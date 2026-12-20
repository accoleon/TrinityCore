# +24 Den of Nalorakk: our five bots' damage against the reference, ability by ability (item 1903)

Reference: raider.io 26582959, Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, fight time 0-125 s (route pulls 1-10), read offline
from the Warcraft Logs cache (`$RUNTIME_ROOT/cache/warcraftlogs`: DamageDone Friendlies event pages from 7389 to 136896 ms,
the fight's Casts events, actors, abilities). Ours: `$RUNTIME_ROOT/evidence/i1903bm/bots-events-final.sqlite.zst`, run_id 3
(l-u) and 4 (a-j), 20 +24 parties, each from its key start to its first wipe (19 parties) or to route pull 11 (g);
`i1903bi` (20 +24 parties, older builds) as a second set in `damage-by-player.txt`; it gives the same ratios.

Affixes: both sides ran Fortified, Tyrannical, Xal'atath's Guile (ours: `Group.run.keystone` running, `affixes "9 10 147 0"`).

Readers: `extract_ours.py DB LABEL OUT.json` (telemetry -> per-party rows), `audit24.py OUTDIR OURS.json[:LABEL]...`
(the reference from the cache, `damage-by-player.txt`, `abilities-<spec>.txt`, `gaps.json`), `bands.py OURS.json`
(`damage-by-target-count.txt`).

Normalisation: damage = health removed on hostile creatures (overkill excluded), pets and guardians on the owner.
In-combat seconds, both sides by one rule: the player's damage events and casts merged where at most 5 s apart, +1 s per
interval (ours agrees with the telemetry's `segment.combat_ms` within 5%). Our telemetry has no crit flag on spell damage,
so crit rate is compared for melee swings only.

## Party level

| | reference | ours, 20 parties | ratio | best party (run 4 i) | ratio |
|---|---|---|---|---|---|
| party damage per in-combat second (sum of the five) | 4.08M | 1.16M | **0.29** | 1.43M | 0.35 |
| Brewmaster | 474k | 171k | 0.36 | 207k | 0.44 |
| Restoration | 87k | 39k | 0.44 | 48k | 0.54 |
| Arms | 1.12M | 341k | 0.31 | 312k | 0.28 |
| Outlaw (as logged) | 894k | 356k | 0.40 | 545k | 0.61 |
| Outlaw without Blade Flurry | 334k | 178k | 0.53 | | |
| Feral | 1.51M | 259k | **0.17** | 313k | 0.21 |

The party ratio is 0.29 per in-combat second, not half. Per route pull our damage is at or above the reference (0.9-2.2 per
spec): the enemies' health is the same, so the total per pull can't be lower. The gap is how fast the damage goes out.

### The main term: how many targets are hit at once

| distinct targets damaged per active second | Brewmaster | Restoration | Arms | Outlaw | Feral |
|---|---|---|---|---|---|
| reference | 10.7 | 6.4 | 10.5 | 9.4 | 11.0 |
| ours | 2.3 | 1.8 | 2.1 | 2.0 | 2.1 |

The reference spends 65-70 of its ~100 active seconds per player hitting 11 or more targets (`damage-by-target-count.txt`).
It chains route pulls 1-10 into a few large packs in about 100 s of combat. Ours spends most active seconds on 1-3 targets.
Every spec's damage scales with target count (cleave, Blade Flurry, Rip/Primal Wrath, Reap the Storm, Keg Smash, Acid Rain),
so most of the 0.29 comes from fighting smaller packs, not from weaker abilities.

At equal target count, counting only the seconds in which the player damaged 7 or more targets (both sides; ours 90-226 such
seconds per spec over the 20 parties, the reference 70-82, Restoration 16):

| spec | reference /s | ours /s | ratio |
|---|---|---|---|
| Brewmaster | 601k | 287k | 0.48 |
| Restoration | 259k | 180k | 0.70 |
| Arms | 1.51M | 703k | 0.47 |
| Outlaw without Blade Flurry | 463k | 318k | 0.69 |
| Feral | 1.94M | 649k | 0.33 |
| party (Outlaw without Blade Flurry) | 4.78M | 2.14M | **0.45** |

So at equal pack size, ours does about half the reference's damage. That is the ability-level gap below.

### Outlaw's Blade Flurry recurses: a defect

Our Outlaw's Blade Flurry 22482 lands up to 853 hits in one second (run 3 l, key time 550 s: the same 17,378 hit repeated on
14 targets dozens of times within milliseconds). The reference's Blade Flurry lands about 41 hits per second at 11+ targets.
Blade Flurry is 48% of our Outlaw's damage, and in the 7+-target seconds it is 2.84M/s against the reference's 724k/s. A
Blade Flurry copy re-triggers Blade Flurry, which inflates our Outlaw's numbers. Read Outlaw without Blade Flurry.

## The gap by spec, ranked by damage lost per in-combat second (all seconds; in brackets the 7+-target seconds)

Lost = reference /s - ours /s for that ability.

**Feral** (0.17; 1.25M/s lost):
1. Rip 1079 - 333k (372k). The reference's Rip is applied by Primal Wrath to every target in its packs. Ours hits 2.7 targets per Primal Wrath against 11.1.
2. Rampant Ferocity 391710 - 211k (230k): Ferocious Bite's splash to Rip'd targets. Ours 0.05 of the reference.
3. Frantic Frenzy 1244079 - 148k (178k): 17.6 hits per cast against 174.5.
4. Dreadful Wound 441812 - 130k (165k).
5. Unseen Swipe 1263908 - 84k (5k at 7+ targets), Tear 391356 76k, Swipe 106785 75k.
Ferocious Bite: 5.1 casts per minute against 11.9, 176k per hit against 247k.

**Arms** (0.31; 780k/s lost):
1. Reap the Storm 446005 - 207k (217k).
2. Bladestorm 50622 - 139k (109k): 24.7 hits per cast against 132.
3. Cleave 845 - 124k (103k): 6.7 casts per minute and 2.0 hits per cast, against 15.3 and 11.1.
4. Dreadnaught 315961 - 90k (84k).
5. Concussive Slam 1300660 - 35k, Rend 388539 33k, Execute 260798 32k (67k at 7+), Overpower 7384 17k (46k at 7+), Slayer's Strike 445579 24k (42k at 7+).
Ours higher: Mortal Strike +31k (9.6 casts per minute and 2.6 hits per cast, against 13.5 and 1.1). Melee crit is 37% ours, 39% reference.

**Brewmaster** (0.36; 303k/s lost):
1. Harmonic Surge 1271011 - 63k (52k).
2. Overwhelming Force 452333 - 36k (41k).
3. Special Delivery 196733 - 33k (22k).
4. Aflame 1301418 - 31k (33k).
5. Keg Smash 121253 - 27k (23k): 2.2 hits per cast against 10.2.
Also low: Chi Burst 148135 22k, Coalescence 1292919 21k, Dragonfire Brew 387621 18k. MISSING: Niuzao's Stomp 227291 15k (20k at 7+; our Niuzao swings but never casts Stomp), and Breath of Fire's damage over time 123725 7k (absent on our side).
Ours higher: Tiger Palm +9k (16.1 casts per minute against 8.3).

**Outlaw** (0.40 as logged; without Blade Flurry 0.53, 156k/s lost):
1. Blade Flurry 22482 - 329k as logged (inflated on our side by the recursion; the reference's Blade Flurry is 56% of its damage).
2. Blade Rush 271881 - 72k (94k): 2.3 casts per minute against 4.7.
3. Blade Flurry 429951 - 59k (84k), MISSING: the reference's second Blade Flurry damage spell; ours never deals it (ours deals 331850 instead, 6k).
4. Instant Poison 315585 - 20k.
5. Between the Eyes 315341 - 16k (28k): 7.0 casts per minute against 10.5, 99k per hit against 158k.
Also low: Venomfang Burst 1306639 11k, Killing Spree 57842/57841 18k together (42k per hit against 81k), Main Gauche 86392 9k (16k at 7+). Dispatch lands 80k per hit against 121k.

**Restoration** (0.44; 49k/s lost):
1. Acid Rain 378597 - 52k (53k); 0.73 of the reference at 7+ targets.
2. Void Eruption 1310209 - 5k (a proc both sides carry).
3. Chain Lightning 188443 - 25k at 7+ targets, MISSING there: ours casts it only into small packs.
Ours higher: Lava Burst, Lightning Bolt and Flame Shock, which the reference does not use.

## Ability flags (the full lists are in `abilities-<spec>.txt`)

- MISSING (in the reference, absent from ours): Niuzao Stomp 227291 and Breath of Fire damage over time 123725 (Brewmaster);
  Blade Flurry 429951 (Outlaw); Impending Victory 202168 (Arms, trivial).
- Cast-only MISSING: Sprint, Grappling Hook, Tricks of the Trade, Feint, Shiv (Outlaw); Shadowmeld, Burn Incense (Feral);
  Gather Berries (Restoration).
- Ours only: Blade Flurry 331850 (Outlaw), Shred 5221 (Feral), Purified Spirit 450820 (Brewmaster), and Lava Burst,
  Lightning Bolt and Flame Shock (Restoration).
- Procs both sides carry, at similar damage per hit (which item, embellishment or affix each comes from is not checked here): Rune of Unleashed Fire 1286970, Rune of
  Lingering 1287663, Venomfang 1306635, Venomfang Burst 1306639, Acidbrood Scourge 1310088, Void Eruption 1310209,
  Breath of Corruption 1305395, Devour Morsel 1305374, Perfected Guillotine 1306624. Their per-second deficit follows the
  target count.

## Caveats

- The reference is one party and 125 s; the 7+-target comparison has 16-82 reference seconds per spec (16 for Restoration).
- Hits per cast counts damage events per cast of the same spell id, or of the cast spell with the same name; triggered
  damage spells with another id show no casts.
- Our windows include each party's wipe at route pull 10 (chain 21) and the walking between pulls. In-combat seconds
  exclude the walking but not the dying end of the stand.
