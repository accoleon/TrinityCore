"""usage: uv run --with numpy python plan_seeds.py kills.json: raid cooldown plans at the kill of 26582959, three seeds of 1000 each: the bellows of Healing
Tide Totem (120 s with First Ascendant 462440), Spirit Link Totem and Rallying Cry (180 s); the tank on the mushrooms near it, the healing as measured"""
import json, sys
import numpy as np
import replay as R
kill = next(k for k in json.load(open(sys.argv[1])) if k["run"] == 26582959); first, cross = R.curve(kill); dur = kill["dur"] - first; ours = R.script("new", [c - first for c in cross], dur)
for w in (None, ((1, 4), (2,), (1,)), ((1, 4), (2,), (3,)), ((1, 4), (2,), (5,)), ((1, 4), (3,), (5,)), ((2, 5), (4,), (3,)), ((2, 5), (3,), (4,)), ((2, 5), (1,), (4,)), ((2, 5), (1,), (3,)), ((1, 5), (3,), (4,)), ((5,), (4,), (3,)), ((0, 3), (4,), (5,)), ((2, 5), (0,), (4,)), ((2, 5), (0, 5), (4,)), ((2, 5), (0, 5), (3,)), ((0, 4), (0, 5), (2,)), ((0, 3), (0, 5), (4,))):
    l = [1000 * np.isfinite(R.replay("ours", ours, dur, 1000, bear="first", floor=.25, reflect=2, soak="tank", raid=w, seed=s)[0].min(1)).mean() for s in (1, 2, 3)]
    print([[i + 1 for i in x] for x in w] if w else "the rule before", [round(x) for x in l], round(np.mean(l)))
