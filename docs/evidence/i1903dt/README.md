# i1903dt: gather size and offering choice at The Den of Nalorakk +24, offline (item 1903)

Base: bots 75e66390504. No party was staged: the analysis reads the +24 parties of i1903dd (runs 3, 5), i1903df (2, 3), i1903dn (3)
and i1903de (4, 5, 7): 579 closed capacity decisions. The numbers under "Expected" are projections, not measurements.

Readers (run in a directory that holds `dd|df|dn|de.sqlite`, `spawns.tsv`, `route.tsv`, with this directory on PYTHONPATH):
`decisions.py` (projection against outcome per gather), `extract.py DB RUNS` (each fight's damage and healing per member and
second), `fights.py` (loss, own healing, healing from others, spikes), `projection_vs_outcome.py` (the new projection on every
fought gather), `replay.py none|late` (the new rule on every logged decision), `sequence.py`, `offerings.py`. `proj.py` is a Python
copy of the C++ projection (`BotGatherCapacity.cpp` `ProjectFight`), written beside it; the C++ itself ran only at boot.

## 1. Was the old projection right? (`decisions.txt`, `fights.txt`)

It was too pessimistic about the tank and blind to the creature that kills parties.

- **The refusing term is the tank's survival** in nearly every refusal. The 10-creature gather of route pulls 4, 5, 6, 8 was
  projected to kill the tank in 8-12 s; 23 of 27 were kills in ~80 s with the tank's lowest health 38% (median).
- **Learned from the wrong fights.** `PartyHeal` was one constant for all healing, but healing received follows the loss: 65% of
  the tank's loss (deciles 0.58-0.75) and 45% of the others' is their own healing. Any fight with one member under 50% pulled the
  constant down to what a small fight needed (model 220-280k a second; 240-580k seen in fights of 8+ creatures).
- **The area damage estimate is not the cause.** Kill time was projected 79 s against 71 s fought for route pulls 1-2, 100 against
  80 for the 10-creature gather: M and a hold at 1.6 / 0.6 at every size.
- **Spirit of Hunger 245855 decides the outcome.** Its Feast of Misery takes 1.34M of a 1.47M member within 5 s (mean of the
  worst member per fight). Every gather of up to 5 creatures without a Spirit: 318 fights, 1 not killed. Route pull 10 alone: 0
  of 59 lost without a Spirit, 8 of 16 with one. Route pulls 4-8 with route pull 7's Spirit: 0 of 14 killed.
- **The lane did not count that Spirit.** `BotPatrolOrders::Joiners` skipped every patrol that belongs to a route pull. Spirit
  11000504 (route pull 7) walks past the first stand (4313, -5033): it joined 57 of 66 fights of route pulls 1-2 after 31-53 s,
  and all deaths and losses of those fights are in the 57.
- **The prefix rule forced the largest gathers.** When the pull's head stood in route pull 8, the smallest candidate was every
  pack from route pull 2-4 on: 10-15 creatures, `forced`, with 14 of 14 lost when the Spirit was among them.

Why i1903de's three models did not enlarge gathers: A shared one healing pool that was mostly the tank's own healing, so it passed
a Spirit pack for the damage dealers (3 of 4 lost); C separated it but seeded the healer at its boss-pull mean (42k a second), so
2-creature gathers failed. None had the Spirit's spike or its arrival.

## 2. Changes

`BotGatherCapacity`: the projection is one stepped fight, KILL_MARGIN (1.5) times as long as the damage makes it. Members heal their
learned share of the loss themselves; the rest is answered by a healing capacity (seed: the healer's model rate x 3; raised by the
best 40 s seen, moved by a fight with a death). A member ends when its pool no longer holds the next burst: for non-tanks the
largest entry spike alive (`bot_gather_incoming.other_spike`, seeded for four entries, learned after) plus 5 s of the rest. Ready
defensive cooldowns no longer count as survival: the plan holds them on a passing pull. Candidates start at the head's own pack.
`BotPatrolOrders::Joiners`: route patrols count, at the pack's centre and at the chain's stand, from the second they arrive.
`BotOfferingOrders` (new controller lane): the choice moved out of `BotDungeonMgr::GateEval`.

**Offerings: weighing by health alone does not work** (`offerings.txt`). Barrel of Apples 11000479 wakes three creatures with 79M
health, Salmon Pool 11000498 one Spirit with 41M. Health alone, with spawns beside a carried pull strictly last, sends the party 745-770 yd
(now 539-564) and into another Spirit. The lane weighs what a creature takes from the party until it is dead (health / party damage x its
damage rate); creatures off the route or of a carried pull count twice. A carried pack is therefore a surcharge, not strictly last.

| rule (approach radius 16 yd, which reproduces the logged order) | offerings | yards | Spirit fought |
|---|---|---|---|
| old | 492, 469, 458, 478, 453, 498 | 539-564 | 11000593 |
| new | 492, 469, 458, 478, 479, 453 | 516-541 | none |

## 3. The new projection on the fights that were fought (`projection_vs_outcome.txt`)

Share of fights it passes at a healing capacity of 140k / 160k a second (the seed is 153k):

| gather | fights | lost | deaths a fight | passes |
|---|---|---|---|---|
| every composition of 2-5 creatures, no Spirit | 318 | 1 | 0-0.16 | 1.00 / 1.00 |
| route pulls 1-2 + Spirit 11000504 | 57 | 5 | 0.96 | 0.39 / 1.00 |
| Spirit, Gatherer, Tender (route pull 11) | 71 | 9 | 1.11 | 0.73 / 0.90 |
| route pull 10 + Spirit | 16 | 8 | 1.25 | 0.50 / 0.62 |
| route pulls 4, 5, 6, 8 (10 creatures) | 26 | 3 | 1.04 | 0.04 / 0.08 |
| route pull 11 whole (8, with its Spirit) | 4 | 3 | 5.0 | 0.00 / 0.50 |
| 9-15 creatures with a Spirit | 14 | 14 | 5.2-5.8 | 0.00 / 0.00 |

The constants (seed factor 3, 40 s window, 2.4 s tank burst) were chosen on these same fights, so this is a fit, not a test. The
second-to-last row is the weak spot: at 160k half of them pass although 3 of 4 were lost.

## 4. Replay of the logged decisions (`replay-*.txt`)

567 of the decisions resolve to creatures (28 do not). A larger gather lasts longer, so a patrol not seen in the logged fight may
reach it; `none` assumes it never does, `late` that it arrives 5 s after the logged fight's end.

| | logged | `late` | `none` |
|---|---|---|---|
| creatures per decision, mean (all) | 4.22 | 4.75 | 6.19 |
| i1903dd parties | 3.94 | 4.56 | 6.05 |
| choice in the 36 lost fights: smaller / same / larger | - | 19 / 12 / 5 | 19 / 12 / 5 |
| choice in the 501 kills: smaller / same / larger | - | 30 / 354 / 117 | 28 / 208 / 265 |

Typical changes: route pulls 3+8 (2 creatures) become 3+4+8 (5); route pull 10 (5) becomes 10+11 (10); route pulls 4-8 forced
(10-15) become 4+6+8 or 2+3+4+8 (5-7). Route pulls 1-2 stay at 4, because the Spirit arrives. `sequence.txt`: a median party's
route pulls 1-8 fall from 365 to 280 projected fight seconds, 10-12 from 312 to 266.

**The reference's 17-creature first gather stays out of reach**: with Spirit 11000504 in it a member's 1.47M health does not
hold the spike plus the rest, at any healing capacity.

## 5. Expected in the combined run

Window: key start to The Hoardmonger's pull or a party's second wipe, `den-key24.stage`. Before = i1903dd run 5, 18 parties.
Other branches of that run also change damage and healing; the first two rows are this lane's own. The times scale the
measured medians by `sequence.txt`'s old/new ratio; the target count is a rough estimate from the mean gather size.

| metric | command | before | expected |
|---|---|---|---|
| creatures per decision, mean, route pulls 1-9 / 10-12 | `../i1903cz/capacity2.py DB RUN`, `chosen` | 3.23 / 4.31 | >= 4.0 / >= 5.0 |
| offerings used; Spirit 11000593 engaged before the boss | `Group.gate.pick` / `use`, `Group.pull.engaged` | 498 in 18 of 18 | 479 for 498; 11000593 in at most 3 of 18 |
| last kill of route pulls 1-8, key s, median | `../i1903dn/trash17.py DB RUN` | 308 (i1903dn: 262) | 200-250 |
| route pull 12 start, key s, median | `../i1903dd/segments.py DB RUN` | 664 | 540-600 |
| route pull 12 to the boss, s, median | same | 442 | 340-390 (the 143 s at 498 becomes one three-creature pack) |
| distinct targets damaged a second | `mplus-compare audit --window run --pulls 12` | 2.3-2.7 | 3.0-3.5 |
| wipes per party before the boss | `capacity2.py` | 0.39 | <= 0.39 |

Watch for: 10+11 gathers that a Spirit reaches (route pull 10 with a Spirit lost 8 of 16), and packs left behind waking when the
head's pack is taken before an earlier route pull.
