"""parties.py SET...: each staged party from the walk to route pull 18: at the Sentinel of Winter after so many seconds from The Hoardmonger's stage line
(the first contact of route pull 18 or before), its wipes and deaths up to then, the Pulverize casts and hits of its Avatar fights."""
from afights import *
for s in sys.argv[1:]:
    db, run = SETS[s]; c = sqlite3.connect(f'file:{RAW}{db}.sqlite?mode=ro', uri=True); run = run or c.execute('select max(run_id) from event').fetchone()[0]
    F = collections.defaultdict(list)
    for f in fights(s): F[f['s']].append(f)
    N = collections.defaultdict(list)
    for g, n in (((int(g), x) for g, x in json.load(open(NAMEHZ1)).items()) if s == 'hz1' else c.execute('select guid,name from bot')):
        if n[:4] in SP: N[n[-2:]].append(g)
    A = collections.Counter(); arr = collections.defaultdict(list)
    for x in sorted(N):
        q = ','.join(map(str, N[x])); e = c.execute(f"select t,json_extract(payload,'$.entry') from event where run_id=? and guid in({q}) and feature='pull' and type='engaged' order by t", (run,)).fetchall()
        if not e or x not in F: continue
        lv = F[x][0]['lv']; first = c.execute(f"select t from event where run_id=? and guid in({q}) and feature='pull' and type='capacity' and json_extract(payload,'$.result')='decide' and json_extract(payload,'$.route_pulls') like '1%' and cast(json_extract(payload,'$.route_pulls') as int)>=16 order by t limit 1", (run,)).fetchone()
        t0 = first[0] if first else e[0][0]; sen = next((t for t, n in e if n == 244100), None); lim = sen or 9e18
        w = c.execute(f"select count(*) from event where run_id=? and guid in({q}) and feature='wipe' and type='wipe' and t<? and t>?", (run, lim, t0)).fetchone()[0]; d = c.execute(f"select count(*) from event where run_id=? and guid in({q}) and feature='death' and type='died' and t<? and t>?", (run, lim, t0)).fetchone()[0]
        P = sum(sp == PULV for f in F[x] for _, sp, *_ in f['ecasts']); H = sum(r[3] == PULV for f in F[x] for r in f['taken']); T = sum(r[3] == PULV and r[1] == 'Brew' for f in F[x] for r in f['taken'])
        print(f"{s} {x} +{lv}: {'at the Sentinel after %d s' % ((sen - t0) / 1000) if sen else 'not at the Sentinel'}, wipes {w}, deaths {d}, Avatar fights {len(F[x])}, Pulverize {P} hits {H} on the tank {T}")
        for k, v in dict(n=1, sen=bool(sen), clean=bool(sen) and w == 0, wipes=w, deaths=d, fights=len(F[x]), pulv=P, hits=H, tank=T).items(): A[lv, k] += v
        if sen: arr[lv].append(round((sen - t0) / 1000))
    for lv in sorted({k[0] for k in A}): print(f"{s} +{lv}: parties {A[lv, 'n']}, at the Sentinel {A[lv, 'sen']} (without a wipe {A[lv, 'clean']}) after {sorted(arr[lv])}, wipes {A[lv, 'wipes']}, deaths {A[lv, 'deaths']}, Avatar fights {A[lv, 'fights']}, Pulverize {A[lv, 'pulv']}, hits {A[lv, 'hits']}, on the tank {A[lv, 'tank']}")
