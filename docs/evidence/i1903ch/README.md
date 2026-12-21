# i1903ch: Brewmaster self-sustain at the +24 first stand (item 1903)

Base: bots 2b8d5f587d6 (i1903ce on bots). Staging: i1903cb's `den-key24.stage` / `den-key2.stage` as is, fresh suffixes,
no GM command. Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1, stand at fight 31.0 s. ce = i1903ce wave 4 (run 7, na-nh).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 5 | c461c48c5c0 | pa-ph (pa staged before two restarts, no keystone start; pb, pe wiped in the gather) | pi |
| 2 | 6 | 85465de2496 (+ `bots stats` Leech line); wave 1's 45 bots were online too | qa-qh (qd wiped in the gather) | qi |

Readers (this directory; the `ref_*` readers import `../../../docs/evidence/i1903-survival24/wcl.py` of the root repo,
which reads the Warcraft Logs cache): `ours_self.py DB RUN WINDOW_S SUFFIX...` (self heals by spell: count, rate,
effective, overheal, crits; absorbs; damage done by spell; casts), `ours_cf.py DB RUN SUFFIX...` (each Celestial Fortune
216521 matched to the heal it came from), `ours_ci.py DB RUN SUFFIX...` (tank casts -40..+40 s from the stand),
`ref_self.py FROM TO`, `ref_cf.py FROM TO`, `ref_goto.py FROM TO` (sphere summons 124506/124503 against 124507 heals),
`ref_cd.py`, `ref_cb.py`; i1903bx's `stand_check.py`, `survival24/stagger.py`, `survival24/death_recap.py`; audit24
(`docs/evidence/i1903-audit24/` of the root repo) per wave in `audit-w1/`, `audit-w2/`, `audit-all/`. Tables in `tables/`.

## Mechanics found and fixed

| component | reference | ours before (ce) | cause | fix |
|---|---|---|---|---|
| Gift of the Ox | 41 summons -> 39 heals 124507 in 32 s, each heal in the same moment as a summon (`ref-gift-of-the-ox.txt`) | spheres held (up to 5) until Expel Harm or 30 s; 124507 0.11/s in the stand's first 10 s | the held-sphere model; the summon rule (one per maximum health taken after armor, before absorbs) matches the reference's 41 summons for ~38 maximum healths | a sphere heals 124507 as it spawns |
| Celestial Fortune | procs on 51% of Vital Flame heals, crit chance ~40-44% | 23% of Vital Flame heals (other heals 38%) | a Vital Flame heal from a damage spell cast with TRIGGERED_DISALLOW_PROC_EVENTS (Aflame, Dragonfire Brew, Harmonic Surge) lands while the monk `CanProc()` is false (Unit.cpp TriggerAurasProcOnEvent -> Spell.cpp:2922 canEffectTrigger) | such a heal waits one update; now 40-44% |
| Black Ox Brew | refills Purifying Brew, one Celestial Infusion charge (BoB at +15.6 s, CI at 1.1, 11.6, 24.4 s) | Energy only (no script; the rotation logs it `cast_unverified`); CI at ~1.6 and ~21 s | no `spell_monk_black_ox_brew` | script + `spell_script_names` row; CI now ~0.4-3.6, ~5-10, ~24-31 s (`wave*-tank-casts.txt`) |
| Leech rating | 555 | 306 (4 Leech tertiaries) | Player::ApplyEnchantment's stat switch drops ITEM_MOD_CR_LIFESTEAL (Empowered Hex of Leeching 7961 helm, Shaladrassil's Roots 7993 boots) | Leech/Avoidance/Speed enchant stats apply: `bots stats Viadokpa` -> `leech 555 (8.04%)` |
| Chi Burst | 17 enemies per cast at the stand | 1-3 at the stand | the line excluded every unit behind the monk; its area triggers 1315/1316 are radius-5 spheres starting on the monk | units within 5 yd + reach of the monk are in the path: 12-17 hits when cast at the pack |
| Vital Flame | 50% of Fire/Nature damage | same | - | correct; the gap is the Fire/Nature damage (Harmonic Surge, Breath of Fire, Aflame, Dragonfire Brew hit counts) |

## Results at the stand (pooled over the parties that stood, cut at the tank's death)

Self heals k/s, first 10 s (`*-stand-10s.txt`):

| source | ref | ce w4 | w1 | w2 |
|---|---|---|---|---|
| Celestial Fortune | 62.3 (13.9/s) | 28.9 (5.9/s) | 32.4 (9.3/s) | 41.4 (9.4/s) |
| Vital Flame | 56.3 (19.8/s) | 46.9 (16.3/s) | 29.3 (19.2/s) | 37.9 (17.0/s) |
| Leech | 29.2 | 17.3 | 24.7 | 34.0 |
| Gift of the Ox | 29.5 (0.7/s) | 5.0 (0.11/s) | 19.8 (0.50/s) | 23.7 (0.54/s) |
| Refreshing Drink | 32.5 | 12.4 | 21.0 | 20.4 |
| Gai Plin's Imperial Brew | 10.3 | 34.6 | 30.4 | 10.1 |
| total self heal | ~225 | ~146 | ~170 | ~183 |
| Celestial Infusion absorb | 77.0 | 34.8 | 68.1 | 70.5 |

32 s from the stand (`*-stand-32s.txt`): self heal ce 209 -> w1 253, w2 249 k/s (reference 325); Celestial Infusion
absorb 29 -> 44, 45 (reference 80); Elixir of Determination 11 -> 14, 23 (40).

| check | ref | ce w4 | w1 | w2 |
|---|---|---|---|---|
| Celestial Infusion casts in 32 s | 3 (1.1, 11.6, 24.4) | 1-2 (CI spent in the gather) | 3 (pc 0.4/9.7/24.7/31.1) | 2-3 |
| Black Ox Brew in the stand | 1 (15.6 s) | 0 (cast in the gather at <= 50% health, no effect) | 0-1, refills from the gather cast | 0-1 |
| Stagger cleared share | 76% (913/1207) | 58% (i1903bx) | 62% (427/692) | 60% (425/709) |
| Leech rating | 555 | 306 | 555 | 555 |
| Brewmaster audit24 /cs ratio | 1 | 0.76 | 0.73 | 0.68 |
| tank damage done k/s, first 10 s (Stagger self ticks included) | ~811 (no Stagger) | 491 | 381 | 478 |
| tank alive at +15 / +30 s | alive | 7/7, 7/7 | 5/5, 4/5 | 4/7, 3/7 |
| tank deaths after the stand s | alive | 31-150 | 26.0, 45.1, 49.2, 54.8, 72.3 | 4.9, 12.1, 14.2, 26.1, 31.2, 42.9, 56.6 |
| route pull 10 | yes | no | no | no |
| audit24 party ratio (/cs) | 1 | 0.50 | 0.49 | 0.50 |
| +2 copy | - | alive | pi alive | qi alive |

## Still open

- The tank still dies at every +24 stand. Last 8 s per death (`wave12-death-recap.txt`): Stagger ticks ~1.0M, Thornclaw
  Gatherer melee 0.7M, Territorial Matriarch 0.5M, Keen-Eyed Striker 0.4M, Spirit of Hunger 0.4M, Earth Bolt 0.2M. Early
  deaths come with a low entry state: qf 30% health at the stand (dies 4.9 s, Earth Bolt 471k + Feast of Misery 368k),
  qe 47%, ph 47%.
- Tank damage at the stand: the rotation's cadence matches the reference (Keg Smash, Blackout Kick, Breath of Fire, Tiger
  Palm every ~4.3 s; casts per s ours KS 0.18, BoK 0.20, BoF 0.12-0.14, TP 0.12-0.15 against 0.2 each). Hits per cast are
  lower: Breath of Fire 7.8 hit/c against 10.6 (whole run), Harmonic Surge ~6 targets per Tiger Palm against 15, Overwhelming
  Force line. These are the pack's spread around the tank (front cone and line), not a spell script; Vital Flame and Celestial
  Fortune follow the Fire/Nature damage.
- Black Ox Brew is still cast in the gather at <= 50% health (row 70), as is Celestial Infusion (row 60); the reference casts
  neither before the stand. Its 2 min cooldown, now reduced by the Brews' cooldown reduction, comes back at +23 to +35 s.
