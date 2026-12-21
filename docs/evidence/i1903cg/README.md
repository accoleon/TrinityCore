# i1903cg: the heal projection on the health scale with a stacked pack (item 1903)

Base: `bots` 7cbcccbf3b7 (waves 1-3), rebased onto `bots` 2b8d5f587d6 (i1903ce landed) for wave 4. Staging: i1903cc's
`den-key24.stage` / `den-key2.stage` as is, fresh suffixes, no GM command. Design: `docs/evidence/i1903-healer24/healer.md`
§4 on main. Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1, stand at 31 s.

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 3 | 91a1a44f9c4 (projection: arrivals, periodic auras, health share, Stagger ticks; gates; Restoration rows) | ma-mh (ma no stand) | mi |
| 2 | 5 | + 793e0a03985 (periodic aura next tick = period - timer; aura list in the row) | na-nh (na, nd, nf, ng no stand) | ni |
| 3 | 6 | + f155551159e (a ground effect's aura counts its next tick only) | oa-oh (oa, oe no stand) | oi |
| 4 | 7 | rebased onto i1903ce (its keystone health-now rows and `not keystone_running` holds kept) | pa-ph (pa no stand) | pi |

Readers: `proj_rows.py DB RUN SUFFIX...` (new: every `Combat.heal.projection` row vs the member's next look-ahead,
`original` and `health_removed`), `survival_cg.py DB RUN SUFFIX...` (new: stand, tank/healer death after it, max route pull,
healer healing on tank/self/dps), copies of `ours_healer.py`, `proj_check.py`, `members.py` (+ `wcl.py`) from
`i1903-healer24`, `heal_targets.py` from `i1903ce`, `audit_extract_ours.py` + `audit24.py` from `i1903cc`.
Tables in `tables/` (`wN-*`), audit in `audit/`; `bot-events-rows.md` = the `docs/bot-events.md` rows of this branch.

## Results (stand 0-30 s, pooled over the parties that stood)

| | ref | i1903cb (22 parties) | w1 | w2 | w3 | w4 |
|---|---|---|---|---|---|---|
| tank: projected loss / health removed per 2.5 s (heal picks, median) | - | 208 / 70 | 84 / 60 | 73 / 56 | 67 / 45 | no tank pick (i1903ce rows) |
| tank: projection rows, loss / removed (median; pooled ratio) | - | - | 82 / 67 (1.26) | 70 / 49 (1.36) | 60 / 42 (1.26) | 77 / 56 (1.27) |
| Restoration: projection rows loss / removed (pooled ratio) | - | - | 20 / 11 (1.30) | 27 / 17 (1.98) | 14 / 13 (1.07) | 0 / 0 (1.54) |
| heal picks on the tank, at 90%+ (proj_check) | 7 in 30 s | 206, 122 (9.4 / 5.5 per party) | 35, 18 | 8, 4 | 31, 13 | 15, 0 |
| direct heals tank / dps / self (heal_targets) | 7 tank | 53 / 17 / 8 (cb w3) | 35 / 50 / 13 | 8 / 26 / 11 | 31 / 27 / 22 | 15 / 53 / 7 (i1903ce w4: 13 / 42 / 11) |
| healer self-heal k/s while alive | 221 | 66 | 61 | 86 | 89 | 34 (i1903ce w4: 46) |
| Healing Tide Totem after the stand (median) | +28.8 | +27.0 (0.18 per party) | +4.2 (1.0) | +1.8 (1.0) | +4.9 (1.0) | +1.9 (1.0) |
| Spirit Link Totem after the stand (median) | none | +21.2 (0.55) | +14.1 (1.0) | +11.9 (1.0) | +8.0 (1.0) | +11.4 (1.0) |
| tank alive at +30 s | alive | 4/7 (cb w3) | 7/8 | 3/5 | 6/7 | 6/8 |
| healer alive at +30 s | alive | 20 s median life | 5/8 | 3/5 | 7/7 | 6/8 |
| +24 route pull 10 reached | yes | 0 | 0 (max 9) | 0 | 0 | 0 (max 5) |
| audit24 party ratio (/cs) | 1 | 0.42 | 0.70 | 0.45 | 0.62 | 0.46 |

The +2 copies reach route pull 13 in every wave. Party gather wipes (no stand): 1, 4, 2, 1 of 8 - the tanks die 16-27 s into the
draw from Earthwhisper Tender 1241214 casts and melee with the healer far away (i1903cf/i1903ce work), not from the heal rows.

Group cooldown claims (`tables/group-cooldown-claims.txt`): `party_incoming_pct(6000)` at the Healing Tide claim 278-318
minimum, 392-536 mean; Spirit Link 235-256 minimum, 340-464 mean; deadly members at the claim 0.4-1.0.

Periodic auras (wave 2 check, projection vs the real ticks in the next 2.5 s): Razor Dive 1238439 1.09, Stagger 124255 1.25,
Rotten Ground 1297701 6.4 (a ground effect: the member walks out of it; wave 3 counts its next tick only).

## The `not keystone_running` holds of i1903ce

Waves 1-3 ran the projection rows alone (no i1903ce rows, no holds): direct heals tank / dps / self 35/50/13, 8/26/11,
31/27/22 against i1903ce w4's 13/42/11, healer self-heal 61-89 k/s against 46, but projected-band picks on the tank at 90%
health or more 13, 3, 10 against 0. The projection now reads the tank on the health scale (60-77 projected against 42-56
removed per 2.5 s, 1.26-1.36x) but still over-forecasts it enough that a Brewmaster at 90%+ projects under the 85/90 bands
(projection rows with the tank at 90%+: median projected 86, its health 2.5 s later 100). The holds stay; wave 4 keeps them
and adds the party cooldowns and the projection: 15/53/7, 0 tank picks at 90%+.
