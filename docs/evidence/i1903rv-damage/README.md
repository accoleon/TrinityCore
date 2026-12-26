# Damage of the Den of Nalorakk parties against their logs, and the gather cuts

Reference logs: 26968381 (+24, route `blood`), 23320902, 24460440, 24953478 (+20). Ours before: i1903rh (`blood`, +21), i1903rm (all routes, +20), i1903qt. Seconds 0 to 620.

- `tables/rank.txt` (`rank.py`): the damage missing per route and specialization, split into the seconds by number of creatures the party strikes (mix) and the damage a second at the same number (rate). `blood`: 278 of 329 M is mix.
- `tables/mix.txt` (`mix.py`): seconds and damage a second by number of creatures struck, log and ours.
- `tables/calib.txt` (`calib.py`): deaths projected for a gather against the gathers with a death, ten sets.
- `tables/replay.txt` (`replay.py`): the older sets' cuts asked again with the new ratios, pace and second of the log.
- `guide/den-of-nalorakk.guide.diff`: the guide change behind `bot_dungeon_guides`' chain 1100; to be made in `dungeon_guides/den-of-nalorakk.guide`.
- `readers/tl.py`, `valley.py`, `g1.py`, `cap.py`, `gap.py`: damage by 20 s, first and last blow of every creature, the first 30 s of the stand, the gather decisions, the quiet seconds with the puller's reason.
- `readers/evis.py`, `cdg.py`: Subtlety's Ancient Arts repeats and Coup de Grace strikes beside the logs.

## The wave (`set.stage`, twelve keys to second 620, server on 2d5b6e3bb1a, its C++ and SQL those of 057c6abea99)

- `tables/accept.txt` (`accept.py`): damage a fight second, fight seconds, seconds without a blow, by specialization, beside the older sets and the logs. A fight second is one in which the party deals more than 0.2 M.
- `tables/when.txt` (`when.py`): the second each gather begins, the boss's begin and end, forces at 620. From the valley's gather to the next: 160 s before, 99 s now.
- `tables/cap-rv.txt`: the gather decisions of `blood`. `tables/deaths.txt` (`deaths.py`): every death with what stood ready.
- `readers/vb.py`, `feast.py`: key vb, Spirit of Hunger 11000565 joins the second gather at second 119.5 outside the pack; two of them channel Feast of Misery (14.0 M health removed, 1.5 to 5.0 M in the other keys).
