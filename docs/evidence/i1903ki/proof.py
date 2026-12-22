"""What each staged Brewmaster's mechanics did, from the event store.  usage: proof.py bots-events.sqlite RUN_ID NAME_SUFFIX [START_MS]"""
import sqlite3, json, sys, collections as C, statistics as st
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True); run = int(sys.argv[2]); suf = sys.argv[3]; t0 = int(sys.argv[4]) if len(sys.argv) > 4 else 0
N = {115129: 'Expel Harm damage', 124507: 'Healing Sphere', 178173: 'Healing Sphere run out', 322101: 'Expel Harm', 1241109: "Niuzao's Resolve", 325153: 'Exploding Keg', 388867: "Exploding Keg's burn", 1262765: 'Empty the Cellar', 1262159: 'Fuel on the Fire', 450617: 'Flurry Strike', 451250: 'Shado Over the Battlefield', 386959: 'Charred Passions', 1263667: 'Celestial Flames splash', 148187: 'Rushing Jade Wind', 107270: 'Spinning Crane Kick', 121253: 'Keg Smash', 205523: 'Blackout Kick', 1263631: 'Awakening Spirit'}
bots = {g: n for g, n in db.execute('select guid, name from bot') if n.startswith('Br') and n.endswith(suf)}
q = "select t, guid, feature, type, payload from event where run_id=? and t>=? and subsystem='Combat' and guid in (%s) and feature in ('damage','heal','cast','aura') order by t" % ','.join(map(str, bots))
D, H, K, X = C.defaultdict(list), C.defaultdict(list), C.Counter(), C.defaultdict(lambda: [0, 0]); types = C.Counter()
for t, g, f, ty, p in db.execute(q, (run, t0)):
    p = json.loads(p); s = p.get('spell'); types[f, ty] += 1
    if f == 'damage' and ty == 'done': D[g, s].append((t, p.get('amount', 0), p.get('crit')))
    elif f == 'heal' and ty == 'done': H[g, s].append((t, p.get('amount', 0), p.get('over', p.get('overheal', 0)) or 0, p.get('crit')))
    elif ty == 'stagger_cleared': X[g, s][0] += 1; X[g, s][1] += p.get('amount', p.get('cleared', 0)) or 0
print(dict(types))
for g, n in sorted(bots.items(), key=lambda x: x[1]):
    out = []
    for (b, s), v in sorted(D.items(), key=lambda x: str(x[0][1])):
        if b == g and s in N:
            nc = [a for _, a, c in v if not c]; pulses = C.Counter(t // 40 for t, _, _ in v); out.append('%s %d hits, median %d, %d pulses, %.1f enemies' % (N[s], len(v), st.median(nc) if nc else 0, len(pulses), st.mean(pulses.values())))
    for (b, s), v in H.items():
        if b == g and s in N: out.append('%s %d heals, median whole %d' % (N[s], len(v), st.median(a + o for _, a, o, _ in v)))
    for (b, s), v in X.items():
        if b == g: out.append('stagger cleared by %s: %d, %d' % (s, *v))
    print('##', n); [print('  ', o) for o in out]
