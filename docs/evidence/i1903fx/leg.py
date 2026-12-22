"""Recorded +24 parties (i1903dd run 5): the seconds from route pull 12 cleared to The Hoardmonger's engage by cause (../i1903eg/split.py), and each creature entry's
health at +24 (the damage one creature took, median over the parties; a pull fought again counts twice) beside the reference's. usage: python3 leg.py"""
import collections, json, pathlib, sqlite3, statistics as st, sys
HERE = pathlib.Path(__file__).resolve().parent; ROOT = pathlib.Path('/home/accoleon/wowmidnight'); sys.path[:0] = [str(HERE.parent / 'i1903eg'), str(ROOT / 'tools/lib')]
import split, zstcache
RT = pathlib.Path('/home/accoleon/wowmidnight-runtime'); db = zstcache.materialize(RT / 'evidence/i1903dd/bots-events-final.sqlite.zst', RT); c = sqlite3.connect(f'file:{db}?mode=ro&immutable=1', uri=True); run = 5
P = split.parties(c, run); T = []
for sfx, t0 in sorted(P.items()):
    r = split.classify(c, run, sfx, t0)
    if not r or r['why'] != 'boss': continue
    p12 = next((t for t, g, f, ty, x, y, p in r['rows'] if f == 'pull' and ty == 'route_pull' and p.get('route_pull') == 12), None)
    cut = next((t for t, g, f, ty, x, y, p in r['rows'] if p12 and t > p12 and f == 'pull' and ty == 'pull' and p.get('result') == 'cleared'), None)
    if cut is None: continue
    k = collections.Counter(r['cls'][int(cut):]); T.append(k); lastuse = max((t for t, g, f, ty, x, y, p in r['rows'] if f == 'gate' and ty == 'use' and p.get('result') == 'used'), default=0)
    k['last use to the boss'] = r['n'] - lastuse
print(f'{len(T)} parties, mean s from route pull 12 cleared to the boss')
for k in sorted({k for t in T for k in t}, key=lambda k: -sum(t[k] for t in T)): print(f'  {k:22s} {st.mean(t[k] for t in T):5.0f}   median {st.median(t[k] for t in T):.0f}')
D = collections.defaultdict(float); E = {}
for s_ in P:
    g = ','.join(str(m) for m in dict(c.execute("select guid,name from bot where name like ?", ('%' + s_,))))
    for k, e, a in c.execute(f"select json_extract(payload,'$.target_guid') k, json_extract(payload,'$.target_entry') e, sum(json_extract(payload,'$.amount')) from event where run_id=? and guid in ({g}) and subsystem='Combat' and feature='damage' and type in ('done','white') group by k", (run,)): D[s_, k] = a or 0; E[s_, k] = e
R = dict((int(l.split()[0]), float(l.split()[4])) for l in open('health-26582959.txt'))
by = collections.defaultdict(list)
for k, a in D.items(): by[E[k]].append(a / 1e6)
print('entry: creatures struck, the median damage taken M, the reference +24')
for e, v in sorted(by.items(), key=lambda x: x[0] or 0):
    if e in R and R[e] > 1: print(f'  {e} {len(v):4d} {st.median(v):7.2f} {R[e]:7.2f}')
