# i1903cj: the tank's projection, the hot timer, the other healer specs' party cooldowns

Slice `i1903cj`, branched from `slice/i1903cg`, then rebased onto `bots` d96349138f2, which contains i1903cg, i1903ch
and i1903ci. One conflict came up in `BotRotationMgrTimelineBuild.cpp`: the arrival now uses
`BotPullApproachOrders::StandWalkMs`. The waves ran before the rebase, on the same code.

## What changed

- **Projection of the tank** (`BotRotationMgrHealProject.cpp`, `BotHealPredict.*`, `BotHealProjectMath.h`)
  - **Health share by school kind.** The health share is kept per school kind: physical, or other. When the 5 s
    window is thin, the member's decayed history (20 s) fills in for it.
  - **Stagger ticks.** These are scored against the ticks that landed over the member's earlier forecasts. When there
    is no score yet, the model is the Purifying Brew it has coming (`SpellHistory::GetNextChargeRemaining`).
  - **Other hits.** The hits on the health scale are scored the same way, against the health they removed, and scaled
    by that score (`hits_scale`, clamped to 0.2-1.5).
  - **Swing value.** The landed swing per role is learned from the melee hits as the member took them (`OnEnemyDamage`).
  - **Swing timing.** A stun, fear or cast holds the swing (`MeleeHoldMs`).
  - **Arriving creatures.** Only a creature chasing into melee arrives (`ChasesIntoMelee`, `MOTION_SLOT_ACTIVE`).
- **Hot timer.** The hot walk of the survival projection starts at `period - GetPeriodicTimer()`
  (`BotRotationMgrTimelineBuild.cpp`).
- **Restoration Shaman** (`264_restoration.dsl`)
  - Removed the `not keystone_running` holds and the keystone-only `lowest_hp` rows.
  - Healing Tide / Spirit Link `group_cd_party` thresholds: 260 / 220.
- **Other healer specs: `group_cd_party` rows**
  - 65 Aura Mastery 220
  - 256 Barrier 220
  - 257 Divine Hymn 260
  - 105 Tranquility 260
  - 270 Revival / Restoral 260
  - 1468 Rewind 260, Zephyr 220
- **Other healer specs: pre-hots and shields.** In a party these use `projected_loss_pct`; raids keep `incoming_pct`.
  - 774 Rejuvenation
  - 115151 Renewing Mist
  - 366155 Reversion
  - 17 Power Word: Shield
  - 194509 Power Word: Radiance
  - 20473 Holy Shock

## Waves

All waves are +24 Den of Nalorakk from `den-key24.stage` (Restoration Shaman Kukokarn, Brewmaster Viadok), plus one
+2 copy (`den-key2.stage`) and the six other healer files (`den-key24-<spec>.stage`). Each spec's library p50
template sits in the healer's slot.

| wave | run | commit (subject) | +24 suffixes | +2 | other healers |
|---|---|---|---|---|---|
| 1 | 3 | health share per school kind, ... (47ddc2243c8) | qa-qh | qi | ra-rf |
| 2 | 4 | chase on the active motion slot (5a527871e3f) | sa-sh | si | ta-tf |
| 3 | 5 | landed swing on the tank (2ca4c849f51) | ua-uh | ui | va-vf |
| 4 | 7 | landed swing before absorbs (c885cdd848c) | wa-wh wj wk | wi | xa-xf |
| 5 | 9 | landed swing as the tank took it (3c2f8f68def) | ya-yh yj yk | yi | za-zf |
| 6 | 11 | hits scored against what they removed (101aff720ad) | ma-mh mj mk | mi | na-nf |

`tables/summary.txt` and `tables/summary-i1903cg.txt` are written by `summary.py`. All rows are +24 parties, over the
stand's first 30 s.

| | tank at 90%+: median projected / later | 90%+ loss / removed | Brewmaster stand loss / removed (`proj_rows`) | direct heals tank/dps/self | tank picks (at 90%+) | Healing Tide / Spirit Link median after stand | tank, healer alive +30 s |
|---|---|---|---|---|---|---|---|
| i1903cg w3 (run 6, no holds) | 84 / 98 | 1.24 | 1.36 | 31/27/22 | 31 (10) | +4.9 / +8.0 | 5/7, 6/7 |
| i1903cg w4 (run 7, holds) | 78 / 93 | 1.21 | 1.26 | 15/53/7 | 0 (0) | +1.9 / +11.4 | 6/8, 6/8 |
| w1 | 87 / 96 | 1.35 | 1.04 | 43/36/12 | 38 (16) | +10.7 / +6.7 | 5/8, 6/8 |
| w4 | 95 / 95 | 1.10 | 0.97 | 29/44/26 | 29 (11) | +5.4 / +7.3 | 5/10, 4/10 |
| w5 | 85 / 93 | 1.13 | 1.03 | 47/40/13 | 52 (18) | +7.2 / +7.8 | 6/8, 5/8 |
| w6 | 88 / 95 | 1.11 | 1.08 | 31/36/21 | 28 (12) | +7.8 / +6.9 | 6/10, 4/10 |

- **Route pull 10** (`tables/w6-survival.txt`): reached by 10 of 11 parties in wave 6; i1903cg reached it in 0-1 of
  9.
- **audit24 party ratio** (`audit/stdout.txt`): 0.84 over the 10 wave-6 +24 parties (best party 1.14). i1903cg's
  first set was 0.70.
- **Healer self-heal**, from `heal_targets.py`: 77 k/s against the reference's 221 k/s.

### Tank picks at 90%+ (`tables/pick-outcome-w4-w6.txt`)

Waves 4-6 have 41 picks:

- Unleash Life 73685: 6
- Riptide 61295: 16 (pre-Riptide among them)
- Healing Surge 8004: 9
- Healing Wave 1064: 10

The tank's lowest health in the next 2.5 s has a median of 74%. It is under 70% after 19 of the 41 picks and under
50% after 4. These picks come before drops the projection saw coming. They are not picks on a tank that stays full.

The i1903cg waves without the keystone holds had the same figure at 83% (26 picks). i1903cg's 0 picks came from the
holds, which this task removes.

### Other healer specs (`tables/w*-healer-cd.txt`)

| spec | cooldown, s after the stand (party_incoming_6s_pct at the cast), waves 1-6 |
|---|---|
| Holy Paladin | Aura Mastery +1.8, +6.0, +19.2, +0.5, +5.7 |
| Holy Priest | Divine Hymn +4.6, +10.9, +10.9, +6.9, +10.6 |
| Restoration Druid | Tranquility +10.5, +8.3, +10.0, +5.5 |
| Preservation | Rewind +13.5, +6.8, +7.0; Zephyr +15.3 |
| Discipline | no Barrier: the library template does not take the talent (`talent-audit --talents` lists no 62618) |
| Mistweaver | no stand in any wave: the party wipes or stalls before it; not read further |

## Still open

- Tank picks at 90%+ are not 0: 28 picks, 12 of them at 90%+, in wave 6.
- The tank's mean health 2.5 s after a row at 90%+ is about 88-91%. The projection's median at 90%+ now sits within
  7 points of it, and the whole-stand loss/removed is 1.08.
- The arriving creatures' share of the forecast is not scored apart from the other hits.
- The healer's self-heal is 77 k/s against the reference's 221 k/s.

## Readers

| reader | what it reads |
|---|---|
| `tank_diag.py DB RUN SUF...` | the tank's projection vs actual, by band |
| `heal_targets.py` | heal targets |
| `proj_rows.py` | projection rows by role and phase |
| `healer_cd.py DB RUN SUF...` | group cooldowns and pre-heals at the stand |
| `survival_cg.py` | survival and route pull |
| `pick_outcome.py DB RUN:SUF,...` | outcomes of the tank picks at 90%+ |
| `summary.py DB RUN:SUF,...` | the wave rows |
| `audit_extract_ours.py` + `audit24.py` | the party damage ratio (other-healer parties are left out) |
