# i1903cn: Restoration self-heal, Razor Dive victims, healer trinket, Restoration/Feral/Arms damage fidelity (item 1903)

Base: slice/i1903cm 81c514f34cf. Staging: i1903cm's `den-key24.stage` / `den-key2.stage` as is (copies here), fresh
suffixes, nine concurrent +24 parties and one +2 copy per wave, no GM command. Reference: Warcraft Logs
Rq8vjW6TXLaMwYPA#1, first stand at fight 31.0 s. Before = i1903cm wave 2 (run 6, xa-xj) from
`$RUNTIME_ROOT/evidence/i1903cm/bots-events-final.sqlite.zst`.

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 4 | a9cf2910e67: Ancestral Awakening 0.8 s spirit delay, Spiritwalker's Grace row, trinket on `pack_stacked`, Razor Dive sticky (keyed by guid only: inert, see below), form swing fix | ya-yh, yj | yi |
| 2 | 5 | c52926e74de: + Razor Dive record keyed by instance, Feral Swipe / Brutal Slash / Unseen Swipe sqrt caps | za-zh, zj | zi |
| 3 | 6 | 01ccca3e0b3 (binary c52926e74de, DSL/SQL only): + keystone healer trinket only at a stand | wa-wh, wj | wi |
| 4 | 7 | cd78d39f2cf (binary c52926e74de, DSL/SQL only): + healer trinket ignores the trash `boss_fight` leg in a keystone | va-vh, vj | vi |
| 5 | 8 | 5101db9f56c: + Arms Bladestorm / Cleave / Colossus Smash sqrt caps | ua-uh, uj | ui |

Readers (this directory): `ref_heals.py [STAND_S] [SPAN_S]` (reference shaman: casts with targets and Healing Wave cast
times, heals by spell self/other with crits and per-hit, every Ancestral Awakening with the heals before it and its
target's health), `ref_dives.py` (Razor Dive 1238440 per Keen-Eyed Striker over the whole fight, same-victim count),
`selfheal.py DB RUN WINDOW_S SUFFIX...` (our healer's self heal by spell over its alive time from the stand, Ancestral
Awakening count and self share). i1903cm's `ours_recap.py`, `rd_dives.py`, `casts.py` and i1903ck's `ours_survival.py` as
there. Outputs `ref-heals-32.txt`, `ref-dives.txt`, `w{1..5}-{recap,survival60,dives,casts,selfheal}.txt`,
`cm-w2-selfheal.txt` (before), `mplus-compare/` (`healer`, `survival`, `kicks`, `audit` text and `all --out` bundles).

## Findings

- **Ancestral Awakening lands 0.81 s after its source heal on retail** (`ref-heals-32.txt`: four procs, each 0.81 s after a
  Healing Wave or Riptide, each 50% of that heal, all on the shaman at 50-80% health). Ours cast 382311 inside the proc,
  when the proccing Healing Wave had just topped its target. Now the spirit heals 0.8 s later and picks then. The proc
  rate (0.42-0.46 per Healing Wave/Riptide direct heal) and amount (~50% of the heal) match; on itself 6-11 of 34-45
  per wave, against 11 of 25 before: our healer is not the lowest member as often as the reference's (the dives spread
  to the damage dealers), and the pick is the lowest health.
- **Spiritwalker's Grace 79206 was never cast** (audit: MISSING (cast); the reference casts it at +11.0). The healer lost
  2-3.4 s windows walking (stand spot `healer_spot` walks of 2.4-3.4 s, Rotten Ground steps) and cancelled casts. The
  new row casts it at the stand while the bot walks with a member hurt: waves 1-4 at +0.0..+6.0 s.
- **Healing Wave on itself stays rare** (0.6-1.8 a minute, reference 5 in 32 s): the reference shaman takes 208k/s of
  Razor Dive; ours 81-145k/s (median by wave), so its projection stays above the self-first rows' 70% more often and the
  Healing Waves go to the dived damage dealers (8.4-13.2 a minute). Self heal per damage taken: reference 226/269 =
  0.84; ours 0.43 (cm w2) -> 0.66, 0.51, 0.75, 0.64 (waves 1-4, medians).
- **Razor Dive is sticky per Striker on retail** (`ref-dives.txt`: 11 of 15 consecutive dives of one Striker hit the same
  player; Striker 10.1 dives the shaman four times, 10.3 the warrior four times). `spell_den_of_nalorakk_razor_dive`
  keeps a valid previous victim at 73%. Wave 1's record was keyed by the creature guid alone, which repeats in every
  instance copy, so every previous victim was looked up on another map (54 of 57 "out of reach"); keyed by instance from
  wave 2. Healer share of dives: 48% (cm w2) -> 41, 40, 43, 32% (waves 1-4), reference 36% (whole fight 7 of 21 = 33%).
- **Healer trinket**: `pull_gather` drops to 0 between a chained gather's packs, and `boss_fight` is true against +24
  trash with ten times the healer's health, so waves 1-3 used the Soulcoiler Ritual Vessel 10-20 s before the stand. In a
  running keystone the healer now uses it only at a guide stand with `pack_stacked(8, 70)`: wave 4 +2.7..+7.9 s
  (median +3.8), reference +5.2.
- **Feral melee**: a form's swing used the weapon's full per-hit damage at the form's 1.0 s round time
  (`Player::CalculateMinMaxDamage` divided by `GetAPMultiplier`, which returns the form's round time in a form). Melee per
  hit 23.3k -> 13.7-15.2k against the reference's 12.5k (cj audit vs waves 1-2).
- **Missing sqrt target caps**: Feral Swipe (beyond 5), Brutal Slash (5), Unseen Swipe (5); Arms Bladestorm 50622 (8,
  holder 227847), Cleave (5), Colossus Smash (8). Unseen Swipe per hit 44-46k -> 24.3k (reference 23.7k); Arms per hit
  in waves 1-4: Bladestorm 66.0k vs 33.6k, Cleave 93.1k vs 48.4k, Colossus Smash 52.5k vs 25.6k (wave 5 checks the fix).
- **Restoration damage** in waves 1-4 is 0.91 of the reference per in-combat second (cj 1.08 with the same tool and
  window): Chain Lightning 2.19 cpm vs 1.57 (per hit 87.5k vs 90.3k), Flame Shock ticks 3.2x (10.7 ticks per cast vs
  8.5), Rune of Unleashed Fire 7x its share (small). No per-hit overage.
- **Tear 391356 (open)**: per tick 41k vs 16.6k, Tear/Rip tick 1.0-1.43 vs the reference's 0.49. Rip ticks every 0.8 s
  (Jagged Wounds 202032 -20% period and haste); `spell_dru_rip_and_tear` sets Tear's tick to 20% x Rip tick x Rip's
  total ticks / Tear's unhasted 4 ticks, and Tear ticks every 1.6 s (5 ticks). Not changed: whether retail's "new Rip's
  damage" counts the hasted/extended Rip needs the reference's Rip tick cadence.

## Results (+24, 32 s from the stand unless named)

| | reference | cm w2 (before) | w1 | w2 | w3 | w4 | w5 |
|---|---|---|---|---|---|---|---|
| healer dead within 32 s | alive | 4/8 | 5/9 | 6/9 | 3/8 (wf no stand) | 5/9 | 7/9 |
| healer dead within 60 s | alive | 8/8 | 9/9 | 9/9 | 7/8 | 9/9 | 8/9 (uc alive) |
| +24 party wiped within 60 s | no | 8/8 | 9/9 | 9/9 | 7/8 | 9/9 | 8/9 |
| route pull 10 with no wipe (+24) | yes | none | none | none | none | none | none (uc: route pull 7, first wipe +269 s) |
| +2 copy | - | xi alive, pull 4 | yi alive, pull 4 | zi alive, pull 3 | wi alive, pull 2 | vi alive, pull 3 | ui alive, pull 8 at 600 s |
| healer self heal, k/s alive (`selfheal.py`) | 226 | 112 | 93 | 88 | 103 | 93 | 107 |
| Healing Wave on itself, k/s | 59 | 8.4 | - | - | - | 8.2 | 15.3 |
| Ancestral Awakening: heals / on itself | 4 / 4 | 25 / 11 | 38 / 7 | 36 / 6 | 34 / 6 | 45 / 11 | 26 / 12 |
| self heal / damage taken (recap medians) | 0.84 | 0.43 | 0.66 | 0.51 | 0.75 | 0.64 | 0.55 |
| healer share of Razor Dives | 36% | 48% | 41% | 40% | 43% | 32% | 56% |
| Soulcoiler Ritual Vessel from the stand, s | +5.2 | -4.6..+21.9 | -15.9..+0.6 | -19.9..-12.9 | -19.9..-1.6 | +2.7..+7.9 | +0.7..+7.8 |
| Spiritwalker's Grace from the stand, s | +11.0 | never | +0.1..+2.7 | +0.0..+0.1 | +0.0..+6.0 | +0.1..+5.3 | +0.1..+3.3 |
| audit party ratio /cs (run window) | 1 | cj 0.78 | waves 1-4 pooled 1.04 | | | | 0.85 |
| Restoration / Feral / Arms ratio /cs | 1 | cj 1.08 / 0.71 / 0.87 | 0.91 / 0.70 / 1.49 (w1-4) | | | | 0.85 / 0.69 / 0.93 |

Razor Dive re-dives with a record (wave 4, Server.log `Razor Dive at`): kept 6, same by the random pick 9, changed 5,
previous dead or not attackable 10, previous is the Striker's victim 6, out of reach 2: 15 of 38 on the same player
against the reference's 11 of 15.

## Still open

- Every +24 party but one (w5 uc, route pull 7) wipes at the first stand; the tank dies 25-50 s in. The ranked gaps
  (`mplus-compare/all-w1-4/report.md`) lead with the tank's gather (mitigation casts 2.47x, walk speed 0.59x) and the
  damage dealers' casts per minute (Feral Swipe 2.1 vs 14.0, Arms Mortal Strike 1.3 vs 9.8 cpm).
- The healer's self heal stays at 88-107k/s: its Healing Waves go to the dived damage dealers. A dive victim that is the
  Striker's own victim or has died breaks the stickiness (16 of 38 re-dives).
- Tear (above) and the remaining Arms per-hit lead (Bladestorm 53.1k vs 33.6k, Cleave 62.1k vs 48.4k, Colossus Smash
  38.8k vs 25.6k in wave 5, after the caps).
