Restoration Shaman on raid finder Nek'zali (3470), slice i1716rs. Before = tree 12a596e2e9 (bots), after = the Earthliving and Stormstream commits. Roster: remeasure5's p.stage (YrXcwT3CxzbGtPQg#1). Each copy is a respelled roster (p, q before; r, s, t, u after) staged into a fresh raid finder Nek'zali with Bot.Stage.SkipFinderItemLevel = 1 and Bot.Raid.Enabled = 1. Encounters 3 and 4 were the p and q bots re-queueing after a restart (21 and 20 players). They are excluded.

Files:
- `<side>-<copy>-ref-players.txt`: `telemetry i1716rs encounter N --ref YrXcwT3CxzbGtPQg#1 --players --stage <copy>.stage`.
- `<side>-<copy>-wcl.txt`: `telemetry i1716rs encounter N --wcl --difficulty raid-finder`.
- `healer-shares.txt`: `share.py` over the ref-players files. It gives every healer's share of raid healing against its reference player.
- `ability-table.txt`: `table.py` over bots-events.sqlite. Per ability it gives effective and raw (amount + overheal) k/s and overheal %, beside the reference player's raw and effective k/s.
- `retail-raw-per-hit.txt`: `raw.py` over the cached Warcraft Logs events of the reference player (YrXcwT3CxzbGtPQg fight 1, source 10). It gives raw per hit by ability, hit or crit, direct or tick.
- `closed-kill-lines.txt`: the Server.log close lines.

Shaman share of raid healing, ratio to the reference player (11.2%) and to the raid finder median (11.3%, n=31):

| side | copy | enc | kill s | targets | raid hps k/s | shaman share | ratio ref | ratio median | overheal |
|---|---|---|---|---|---|---|---|---|---|
| before | p | 1 | 147.8 | 8 | 333.4 | 11.4% | 1.02 | 1.01 | 21.9% |
| before | q | 2 | 142.0 | 7 | 287.5 | 11.4% | 1.02 | 1.01 | 38.0% |
| after | r | 5 | 154.0 | 13 | 329.5 | 15.1% | 1.35 | 1.34 | 32.4% |
| after | s | 6 | 145.6 | 13 | 521.3 | 16.8% | 1.50 | 1.49 | 21.7% |
| after | t | 11 | 154.4 | 20 | 493.7 | 16.3% | 1.45 | 1.44 | 18.1% |
| after | u | 12 | 144.2 | 4 | 327.8 | 12.9% | 1.15 | 1.14 | 37.9% |

- Before: median 1.02, worst 1.02. After: median 1.40, worst 1.50.
- Reference raid hps is 419.8 k/s; the raid finder median shaman overheals 57%.
- remeasure5 (tree 5dda60c47f) measured 1.31 and 1.50 at raid hps 517 and 523 k/s.
- All kills: 25 players, 0 deaths, and faster than the 156.1-195.2 s band.

Raw per cast against retail (the reference player's raw = amount + overheal from its Warcraft Logs events):
- Chain Heal is 199-258 k raw per cast, against 201 k (9 casts, 5.3 hits per cast; ours 5.3-5.8). Retail overheal is 80-88%; ours is 0-9%.
- Riptide is 141-180 k raw per cast, against 190 k (retail overheal 72-90%, ours 23-41%). Retail has 14 hits per cast and ours about 12. Riptide recharge is 6 s (charge category 1228), so 21 casts in 154 s are within the charges.
- Healing Rain is 15-31 k/s raw, against at least 39.7 k/s.
- Healing Stream Totem is 6-9 k/s raw, against 14.6.
- Earthliving is 6.7-11.9 k/s raw, against 14.4.
- Stormstream is 1-2 k/s raw, against 14.6 (3 casts in retail, 0-1 here).

No ability's raw output per cast is above retail by more than about 1.28 (Chain Heal under Ascendance, +3 jumps from 114052 effect 8). We found no missing target cap, no unenforced cooldown or charge, no proc that never fades, and no doubled modifier.

The share above the band comes from two things. The shaman's heals land on injured allies (overheal 18-38% against the median's 57%). The other bot healers bring less raw healing, so the raid stays injured. In the pulls with heavy raid damage (s, t: raid hps 494-521 k/s), Chain Heal is cast 16 times against the reference's 9. The bot's mana stays at 92-100% of 250000 (cast_verified power_before), so mana never limits it.
