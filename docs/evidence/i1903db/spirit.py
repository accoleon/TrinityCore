"""Per party and Spirit of Hunger fight: time from first hit to death, Feast channels and hits, party damage share on the Spirit."""
import sqlite3, json, sys, collections, statistics as st
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
names = dict(c.execute("select guid, name from bot"))
def party(g):
    n = names.get(g, '?'); return n[-2:]
dmg = collections.defaultdict(list)  # (party, target_guid) -> [(t, guid, amount, killed)]
tot = collections.defaultdict(list)  # party -> [(t, amount)]
for t, g, p in c.execute("select t, guid, payload from event where run_id=? and subsystem='Combat' and feature='damage' and type='done'", (run,)):
    j = json.loads(p)
    pa = party(g)
    tot[pa].append((t, j['amount'], j.get('target_entry')))
    if j.get('target_entry') == 245855:
        dmg[(pa, j['target_guid'])].append((t, g, j['amount'], j.get('killed')))
hits = collections.defaultdict(list)
for t, g, p in c.execute("select t, guid, payload from event where run_id=? and subsystem='Combat' and feature='damage' and type='taken' and payload like '%\"spell\":1238725%'", (run,)):
    j = json.loads(p); hits[(party(g), j['source_guid'])].append((t, g))
for v in tot.values(): v.sort()
rows = []
for (pa, sg), ev in sorted(dmg.items()):
    ev.sort()
    segs = [[ev[0]]]
    for e in ev[1:]:
        if e[0] - segs[-1][-1][0] > 20000: segs.append([e])
        else: segs[-1].append(e)
    for s in segs:
        t0, t1 = s[0][0], s[-1][0]
        killed = any(e[3] for e in s)
        h = [x for x in hits[(pa, sg)] if t0 - 3000 <= x[0] <= t1 + 6000]
        chans = 0; last = -1e18
        for x in sorted(h):
            if x[0] - last > 2500: chans += 1
            last = x[0]
        on = sum(e[2] for e in s)
        allp = sum(a for t, a, te in tot[pa] if t0 <= t <= t1)
        rows.append((pa, sg[-4:], (t1 - t0) / 1000, killed, chans, len(h), on / 1e6, allp / 1e6, on / allp if allp else 0))
print('| party | spirit | fight s | killed | Feast channels | hits | on Spirit M | party M | share |')
print('|---|---|---|---|---|---|---|---|---|')
for r in rows:
    print('| %s | %s | %.1f | %s | %d | %d | %.1f | %.1f | %.2f |' % r)
k = [r for r in rows if r[3] and r[2] > 5]
if k:
    print('\nkilled fights: n %d, time to die median %.1f s (p10 %.1f, p90 %.1f), channels median %s, hits median %s, share median %.2f' % (
        len(k), st.median(r[2] for r in k), sorted(r[2] for r in k)[len(k)//10], sorted(r[2] for r in k)[9*len(k)//10],
        st.median(r[4] for r in k), st.median(r[5] for r in k), st.median(r[8] for r in k)))
nk = [r for r in rows if not r[3] and r[2] > 5]
if nk:
    print('not killed (wipe/reset) fights: n %d, length median %.1f s, channels median %s, hits median %s, share median %.2f' % (
        len(nk), st.median(r[2] for r in nk), st.median(r[4] for r in nk), st.median(r[5] for r in nk), st.median(r[8] for r in nk)))
pp = collections.Counter(); 
for r in rows: pp[r[0]] += r[5]
print('hits per party', sorted(pp.values()), 'median', st.median(pp.values()))
sp = collections.defaultdict(set); fi = collections.Counter(); ch = collections.Counter()
for r in rows:
    sp[r[0]].add(r[1]); fi[r[0]] += 1; ch[r[0]] += r[4]
print('per party: Spirits fought median %s, Spirit fights median %s, Feast channels median %s' % (
    st.median(len(v) for v in sp.values()), st.median(fi.values()), st.median(ch.values())))
