"""What the controller's plan does with the boss health of each logged kill: at each bellow it schedules (at Spoiled Supplies) the time left is read from the
health lost so far, the later bellows that end in that time are listed, and the cooldowns ready go to the last ones first.  Every window counts as equally
dangerous.  usage: uv run --with numpy python plan_live.py kills.json"""
import json, sys
import replay as R
CD = {"Tide": 120, "Rally": 180, "Spirit Link": 180}
for kill in sorted((k for k in json.load(open(sys.argv[1])) if k["level"] >= 21), key=lambda k: -k["level"]):
    first, cross = R.curve(kill); dur = kill["dur"] - first; casts = R.script("new", [c - first for c in cross], dur); b = [t for t, a in casts if a == "bellow"]
    boss = {i for i, g in kill["npc"].items() if g == 241812}; rows = sorted(r for k, v in kill["pos"].items() if k.split(".")[0] in boss for r in v)
    share = lambda t: next((r[4] / r[5] for r in reversed(rows) if r[0] - first <= t), 1.0)
    ready = dict.fromkeys(CD, 0); used = {}; note = []
    for i in range(1, len(b)):
        now = max(b[i] - 15.8, b[i - 1] + 3); left = share(now) * now / max(1e-9, 1 - share(now)); w = [b[i] + 40.1 * k for k in range(13) if k == 0 or b[i] + 40.1 * k + 10 <= now + left]
        plan = {}; busy = {c: [ready[c] - CD[c]] if ready[c] else [] for c in CD}
        for t in reversed(w):
            c = next((c for c in CD if all(abs(t - 2 - u) >= CD[c] - .5 for u in busy[c])), None)
            if c: plan[t] = c; busy[c].append(t - 2)
        note.append(f"{now + left:.0f}")
        if b[i] in plan: c = plan[b[i]]; used[i + 1] = c; ready[c] = b[i] - 2 + CD[c]
    print(f"{kill['run']} +{kill['level']}, {dur:.0f} s: bellows cast at {[round(t) for t in b]}; end read at each from the second on {', '.join(note)}; cooldowns", ", ".join(f"{k}: {v}" for k, v in used.items()))
