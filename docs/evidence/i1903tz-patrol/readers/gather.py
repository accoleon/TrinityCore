"""gather.py REPORT.json: per set and route the seconds of the second gather and the second it begins, key by key, from the place rows of mplus-run's report; * marks a
key cut inside the place. Then the first second of The Hoardmonger's fight."""
import json,sys,statistics,collections
d=json.load(open(sys.argv[1])); G=collections.defaultdict(list)
for n,s in d['sets'].items():
    for k in s['keys']:
        p=next((p for p in k['places'] if p['place']=='second gather'),None)
        b=next((t['start'] for b in k['bosses'] if b['name']=='The Hoardmonger' for t in b['tries'][:1]),None)
        if p: G[n,k['route']].append((k['key'],round(p['seconds']),p['finished'],round(p['start']),b and round(b)))
for g,v in G.items():
    print(g,len(v),'keys, median',statistics.median(x[1] for x in v),'|',' '.join(f"{k}:{s}{'' if f else '*'}(from {st})" for k,s,f,st,_ in sorted(v,key=lambda x:x[1])))
    b=[x[4] for x in v if x[4]]; print('   The Hoardmonger first struck in',len(b),'keys',sorted(b),'median',statistics.median([x or 9999 for x in (y[4] for y in v)]))
