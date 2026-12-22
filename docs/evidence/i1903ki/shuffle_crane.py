"""Does Spinning Crane Kick grant Shuffle? The logged ends of Shuffle at which the two rules (with and without 1 s a hit of 107270) differ.  usage: shuffle_crane.py LOGS.json ..."""
import json, sys
G = {121253: 5000, 205523: 3000}; n = 0; ok = [0, 0]
for f in sys.argv[1:]:
    for r in json.load(open(f)):
        e = r['ev']
        if 'dmg' not in e: continue
        def ends(crane):
            g = sorted([(x['timestamp'], G[x['abilityGameID']]) for x in e['casts'] if x['abilityGameID'] in G] + ([(t, 1000) for t in sorted({x['timestamp'] // 60 * 60: x['timestamp'] for x in e['dmg'] if x['abilityGameID'] == 107270}.values())] if crane else []))
            end, out = None, []
            for t, d in g:
                if end is not None and t > end: out.append(end); end = None
                end = min(max(end or t, t) + d, t + 15000)
            return out + ([end] if end else [])
        a, b = ends(False), ends(True)
        for x in (x['timestamp'] for x in e['buffs'] if x['abilityGameID'] == 215479 and x['type'] == 'removebuff'):
            ea = min((y - x for y in a), key=abs, default=None); eb = min((y - x for y in b), key=abs, default=None)
            if ea is None or eb is None or abs(ea - eb) < 400 or min(abs(ea), abs(eb)) > 1500: continue
            n += 1; ok[abs(eb) < abs(ea)] += 1; print(r['code'], 'logged end', x, 'without', round(ea), 'with', round(eb))
print('ends that tell the rules apart', n, 'nearer without', ok[0], 'nearer with', ok[1])
