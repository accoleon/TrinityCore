# The second gather's burst, Den of Nalorakk +24 (item 1903)

Three waves of eight keys (one per build) against lq13 (eight keys, the same core commit as the base) and four logs. h0 = the Spirit of Hunger's
first hit after 100 s. M/s, means; `p` = share of random splits of the keys with a difference as large (`cg_cmp.py`, no correction for the
number of measures or waves).

| | logs | lq13 | w1 | w2 | w3 | w3 - lq13 |
|---|---|---|---|---|---|---|
| best 10 s | 4.9-6.6 | 3.27 | 3.99 | 3.66 | 4.30 | +1.03, p 0.021 |
| first 30 s | 3.8-4.3 | 2.38 | 2.84 | 2.64 | 3.01 | +0.63, p 0.048 |
| first 60 s | 3.1-3.5 | 2.33 | 2.56 | 2.44 | 2.66 | +0.33, p 0.035 |
| Spirit lives, s | 52-62 | 91 | 73 | 80 | 76 | -15, p 0.048 |
| last creature, s after h0 | - | 91 | 74 | 84 | 77 | -14, p 0.068 |
| member-seconds over 40 yd from the tank, h0-6..+10 | - | 0.11 | 0.21 | 0.31 | 0.07 | |

w1's key bb took a Spirit in the first gather (h0 90 s in `waves.txt`); `held.txt` and `present.txt` use its second one.

- `waves.txt` per key and pooled, `present.txt` arrival and cooldowns from it, `held.txt` who is far away and what holds it, `logs.txt` the logs.
- The Spirit's share of the damage at h0+10..+50 is 0.21 (w1), 0.25 (lq13), 0.22 (logs): the focus is not what is missing, the rate is.
- What holds members back is the Spirit of Hunger 11000593 beside the trail (`BotWayOrders`): the tank passes it at 18-21 yd, the lane keeps
  members 21.5 yd off and a creature on no pull is never let go. This differs by chance from wave to wave and moves every row of the table.
