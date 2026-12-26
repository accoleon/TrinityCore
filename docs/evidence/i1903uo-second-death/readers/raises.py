"""Raises and deaths of the cached Warcraft Logs pages. usage: raises.py DIR..."""
import collections, glob, gzip, json, re, sys
deaths, res, casts = (collections.defaultdict(set) for _ in range(3))
files = 0
for d in sys.argv[1:]:
    for path in glob.glob(d + "/**/*.json*", recursive=True):
        try:
            text = (gzip.open if path.endswith(".gz") else open)(path, "rt").read()
        except Exception:
            continue
        if '"type"' not in text: continue
        code, fight = re.search(r'code: \\?"(\w+)', text[:3000]), re.search(r"fightIDs: \[(\d+)\]", text[:3000])
        if not code or not fight: continue
        files += 1
        key = (code[1], int(fight[1]))
        try: root = json.loads(text)
        except ValueError: continue
        stack = [root]
        while stack:
            n = stack.pop()
            if isinstance(n, dict):
                k, t = n.get("type"), n.get("timestamp")
                if t is not None:
                    if k == "death" and n.get("targetID", -1) > 0: deaths[key].add((t, n["targetID"]))
                    elif k == "resurrect": res[key].add((t, n.get("sourceID"), n.get("targetID"), n.get("abilityGameID")))
                    elif k == "cast" and n.get("sourceID", -1) > 0: casts[key].add((t, n["sourceID"], n.get("abilityGameID")))
                stack.extend(v for v in n.values() if isinstance(v, (dict, list)))
            elif isinstance(n, list): stack.extend(n)
print("pages", files, "fights", len(set(deaths) | set(res) | set(casts)), "raises", sum(map(len, res.values())))
delays, close = [], []
for key, rows in sorted(res.items()):
    last = {}
    for t, s, who, spell in sorted(rows):
        died = max((x for x, w in deaths[key] if w == who and x <= t), default=None)
        others = [c for c in casts[key] if died and died <= c[0] <= t and c[1] not in (who, s)]
        gap = (t - last[who]) / 1000 if who in last else None
        last[who] = t
        if died: delays.append((t - died) / 1000)
        if gap is not None: close.append((key, who, gap))
        print("RAISE", key[0], key[1], "spell", spell, "death_to_raise_s", None if died is None else (t - died) / 1000, "since_last_raise_of_player_s", gap, "other_players_casts", len(others))
delays.sort()
if delays: print("SUM raises", len(delays), "median", delays[len(delays)//2], "p90", delays[int(len(delays)*.9)], "max", delays[-1])
print("second raises", close)
