# i1903cm: the Restoration Shaman's death at the +24 first stand (item 1903)

Base: slice/i1903ck 02cc28f2204 (tank and damage dealer facing, not yet on bots). Staging: i1903ck's `den-key24.stage` /
`den-key2.stage` as is (copies here), fresh suffixes, no GM command. Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1, first
stand at fight 31.0 s, window 31-63 s. Before = i1903ck waves 2-3 (run 3, ta-th / ua-uh) from
`$RUNTIME_ROOT/evidence/i1903ck/bots-events-final.sqlite.zst`.

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 3 | 0a1a17519d5: Restoration self-first rows, Astral Shift on its projection, Chain Lightning on the projection, healer trinket after the gather | va-vh, vj | vi |
| (diagnostic) | 4 | 0a1a17519d5 + `Logger.scripts.ai` debug: Razor Dive cast results (all 8 attempts `result 0`, so the hold is the no-target wait) | wa-wd | - |
| 2 | 6 | 2d582895174: + SmartAI redraws a timed cast's initial timer after a no-target wait of 2 s or more | xa-xh, xj (xd wiped in the gather) | xi |

Readers (this directory): `ref_recap.py [STAND_S] [SPAN_S]` (reference shaman: damage taken by ability, Razor Dive per
member and tick, self heals, absorbs, buffs, defensive/trinket casts, distance to the tank / Strikers / Spirit of Hunger),
`ours_recap.py DB RUN WINDOW_S SUFFIX... [--json]` (the same per party + pooled medians), `rd_dives.py DB RUN WINDOW_S
SUFFIX...` (Razor Dive applications per victim from the tick sequence, gaps between dives), `rd_tick.py DB RUN`
(single-stack tick per role), `casts.py DB RUN WINDOW_S SUFFIX...` (healer casts: self / others / damage), i1903ck's
`ours_survival.py` (deaths within 60 s). audit24 per wave in `audit-w1/`, `audit-w2/`. Outputs `ref-recap-32.txt`,
`{ck-w23,w1,w2}-{recap,dives,casts}.txt`, `w*-survival60.txt`, `rd-tick.txt`.

## Death recap (32 s from the stand, cut at the healer's death)

| | reference | ck w2+w3 (14) | cm w1 (9) | cm w2 (8) |
|---|---|---|---|---|
| healer dead within 32 s | alive | 8 (3.6-30.1 s) | 7 (3.8, 4.3, 7.0, 9.1, 12.7, 26.6, 27.8) | **4** (3.1, 14.5, 15.2, 25.6) |
| damage taken before absorbs, k/s (median) | 269 | 175 | 309 | 248 |
| Razor Dive 1238439 on the healer, k/s | 208 | 110 | 155 | 136 |
| Feast of Misery 1238725 (Spirit of Hunger), k/s | 23 | 14 | 16 | 0 |
| healer self heal, k/s | **226** (Healing Wave 59, Chain Heal 34, Ancestral Awakening 23, Riptide 18) | 97 | 110 | 106 |
| heals from others, k/s | 16 | 8 | 6 | 7 |
| absorbs on the healer, M | 0.85 (Soulcoil 0.41, Condensation 0.37, Wind Barrier 0.07) | 0.45 (Soulcoil 0.39) | 0.46 (0.33) | **1.17 (1.03)** |
| Soulcoiler Ritual Vessel use from the stand, s | +5.2 | -11.7 to -4.5 | -0.6 to +8.5 (7 of 9 at -0.6..+1.6) | -4.6 to +21.9 (4 of 8 at -1.2..+0.9) |
| Astral Shift | +0.7, up 38% | +0.1..+0.3 | +0.0..+1.4 | +0.0..+0.5 |
| direct heals on itself (share) | 11 of 22 (50%) | 26% | 32% | 38% |
| damage casts per minute alive | 0 | 9.1 | 8.5 | 6.4 |
| distance to the tank at hits, yd | 9.5 | 15.0 | 11.2 | 8.9 |

The reference's distance to the nearest Keen-Eyed Striker at its hits is 20.6 yd and to the Spirit of Hunger 9.3 yd: the
reference healer stands as close as ours. Razor Dive targets a random player in 50 yd, so position does not change who
it hits. The "Soulcoil Barrier 2.17M" in the task is more than the 0.41M the reference shaman absorbs itself. Earth Shield
383648 is on our healer (its 379 heals land on itself, Water Shield recasts it with Elemental Orbit); the reference's
Earth Shield heals it at 6k/s, so Earth Shield is not the gap.

## Razor Dive (fidelity)

- **Per tick and duration match.** A single stack's first tick: ours 216-247k by role (`rd-tick.txt`, wave 1), the reference
  shaman's 222-234k without Astral Shift (139k under it, 279k = two stacks, 465k = two stacks after Astral Shift drops).
  Episodes last 11 ticks (10 s, SpellDuration 1) in both. The aura stacks to 5 (SpellAuraOptions CumulativeAura 5) and
  one stack per dive, on retail too.
- **The dives came together.** The reference's four Strikers dive 3.3-6.5 s apart (casts 30.5, 35.8, 39.4, 51.5, 58.0,
  61.6, 70.1, ...), at most two stacks on the shaman. Ours: median gap 1.7 s (ck) and 1.4 s (w1), 29 of 43 gaps under 2 s.
  Two or three stacks landed on the healer within 3 s (ticks 150k, 301k, 452k), and 4 of the 7 wave 1 healer deaths
  are this, killed by the Keen-Eyed Striker with 2-4 stacks (vh 3.8, vd 4.3, vg 9.1, vj 12.7 s).
- **Cause:** `SmartScript::ProcessAction` SMART_ACTION_CAST makes an in-combat timed cast with no target wait
  (`RetryLater`) (a596d61cf14). While the tank drags the pack, no player but the tank (the top threat) is within 50 yd.
  Every Striker's timer runs out during the drag (timeline rows: due at -8.8, -2.8, +1.4 s) and they all fire within
  1.2 s once the party is in range. The diagnostic wave's SmartAI debug lines show every attempt as `result 0`: the
  hold is the no-target wait, not a failed cast.
- **Fix (wave 2):** a wait of 2 s or more redraws the event's initial timer (Razor Dive: 0-9 s) once a target is
  there. Gap median 2.9 s, 16 of 48 under 2 s. Healer deaths within 32 s: 4 of 8.
- **Healer share of dives:** 27 of 56 (48%) in w2, 31 of 64 in ck, against 5 of 14 (36%) on retail. The random-not-top
  pick reads the threat list, which holds the healer on every Striker. Retail's Strikers keep one victim each (source 1
  dives the shaman four times, source 3 the warrior four times). Not changed here.

## Results

| | reference | ck w2+w3 | cm w1 | cm w2 |
|---|---|---|---|---|
| healer dead within 32 s / alive at +60 s | alive / alive | 8/14 / 2 (ta, tb) | 7/9 / 0 | 4/8 / 0 (xf last, 59.0 s) |
| tank dead within 32 s | alive | 3/14 | 4/9 | 3/8 |
| +24 party wiped within 60 s | no | 12/14 | 9/9 | 8/8 |
| route pull 10 with no wipe (+24) | yes | none | none | none |
| +2 copy | - | ti, ui alive | vi alive (route pull 4, the stack restarted) | xi alive, route pull 4 |
| Razor Dive single-stack tick | 222-234k | - | 216-247k | 193-233k |
| audit24 party ratio (/cs) | 1 | 0.79 | 1.04 | 1.04 |

The audit24 ratio runs from the key start to each party's first wipe. In waves 1-2 every party wipes at the first stand,
so the window is the gather plus the stand's opening, where damage per combat second runs high. Do not compare it with
ck's longer windows.

## Still open

- **Self heal is half the reference's** (106-110 against 226k/s). The self-first rows raise the self share to 38% and cut
  damage casts from 9.1 to 6.4 a minute. The gap is the heals themselves: Healing Wave on itself 59k/s on retail (5 casts
  in 32 s). Ours is 1.9 casts a minute alive, with cast-free gaps of 2-3 s while the healer walks out of Rotten Ground
  1297701 (hazard avoidance claims the bot for 0.5-1.8 s, several times a stand: vb at +7.3, +10.4, +24.4, +25.9). Ancestral Awakening (23k/s on
  retail) is near zero for ours.
- **Healer pick of the Strikers** (above): 48% of dives against 36%.
- **The trinket** now goes at the stand (+0..+1.6 s) instead of 5-12 s before it, but still not at the reference's +5.2 s:
  `pull_gather` is already 0 at the tank's stop. Its absorb on the healer rose 0.33 -> 1.03M in w2.
- **Every +24 party still wipes at the first stand** (tank 27-55 s after the healer or with it). The healer's survival
  moved 7/9 -> 4/8 dead within 32 s, but no party reaches route pull 10.
