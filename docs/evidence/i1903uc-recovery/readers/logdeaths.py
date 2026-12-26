#!/usr/bin/env python3
"""How long a dead player of the logged Mythic+ fights is away: every player death of the cached Warcraft Logs pages, with the
seconds to the player's next own cast (the pages of the same report and fight that hold casts).
usage: logdeaths.py CACHE_DIR"""
import collections, glob, gzip, json, re, sys

deaths, casts = collections.defaultdict(set), collections.defaultdict(list)
for path in glob.glob(sys.argv[1] + "/*.json.gz"):
    with gzip.open(path, "rt") as handle:
        text = handle.read()
    head = text[:1500]
    code, fight = re.search(r'code: \\?"(\w+)', head), re.search(r"fightIDs: \[(\d+)\]", head)
    if not code or not fight or '"type"' not in text:
        continue
    key = (code[1], int(fight[1]))

    def walk(node):
        if isinstance(node, dict):
            kind, at = node.get("type"), node.get("timestamp")
            if at is not None and kind == "death" and node.get("targetID", -1) > 0:
                deaths[key].add((at, node["targetID"], node.get("targetInstance", 0)))
            elif at is not None and kind in ("cast", "resurrect") and node.get("sourceID", -1) > 0:
                casts[key].append((at, node["sourceID"], kind, node.get("targetID"), node.get("abilityGameID")))
            for value in node.values():
                if isinstance(value, (dict, list)):
                    walk(value)
        elif isinstance(node, list):
            for value in node:
                walk(value)
        
    try:
        walk(json.loads(text))
    except ValueError:
        continue
away = []
for key, rows in sorted(deaths.items()):
    own = collections.defaultdict(list)
    raised = collections.defaultdict(list)
    for at, source, kind, target, _ in casts[key]:
        (raised[target] if kind == "resurrect" else own[source]).append(at)
    count = collections.Counter()
    for at, who, instance in sorted(rows):
        if instance or len(own[who]) < 20:
            continue
        count[who] += 1
        # A cast in flight at the death is no return.
        back = min((t for t in own[who] if t > at + 500), default=None)
        res = min((t for t in raised[who] if t >= at), default=None)
        how = "raised" if res is not None and back is not None and res <= back else "other"
        away.append((key, who, count[who], None if back is None else (back - at) / 1000, how))
for row in away:
    print(row[0][0], row[0][1], "player", row[1], "death", row[2], "back_s", row[3], row[4])
for how in ("raised", "other"):
    for later in (False, True):
        values = sorted(r[3] for r in away if r[3] is not None and r[4] == how and (r[2] > 1) == later)
        if values:
            print("SUM", how, "second or later" if later else "first", len(values), "median", values[len(values) // 2], "p90", values[int(len(values) * .9)], "max", values[-1])
