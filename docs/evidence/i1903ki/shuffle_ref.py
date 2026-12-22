"""Shuffle 215479 in the ranked runs: does a grant add to what is left (15 s at most) or only replace a shorter rest? The time each rule gives for the buff's end against the logged removal."""
import json, statistics as st, sys
o = json.load(open(sys.argv[1])); G = {121253: 5000, 205523: 3000}
res = {}
for rule in ('longest', 'add 15', 'add 15, crane 1 s a hit'):
    err = []; miss = 0
    for r in o:
        e = r['ev']; g = [(x['timestamp'], G[x['abilityGameID']]) for x in e['casts'] if x['abilityGameID'] in G]
        if 'crane' in rule: g += [(t, 1000) for t in sorted({x['timestamp'] for x in e['dmg'] if x['abilityGameID'] == 107270})]
        g.sort(); rem = [x['timestamp'] for x in e['buffs'] if x['abilityGameID'] == 215479 and x['type'] == 'removebuff']; app = [x['timestamp'] for x in e['buffs'] if x['abilityGameID'] == 215479 and x['type'] == 'applybuff']
        end = None; ends = []
        for t, d in g:
            if end is not None and t > end: ends.append(end); end = None
            end = t + d if end is None else max(end, t + d) if rule == 'longest' else min(max(end, t) + d, t + 15000)
        for x in rem:
            c = [y for y in ends if abs(y - x) < 20000]
            if c: err.append(min((y - x for y in c), key=abs))
            else: miss += 1
        res.setdefault(rule, [0, 0]); res[rule][0] += len(ends); res[rule][1] += len(rem)
    print(rule, 'predicted ends', res[rule][0], 'logged', res[rule][1], 'without a predicted end', miss, 'error ms', [round(z) for z in st.quantiles(err, n=8)] if len(err) > 2 else err)
