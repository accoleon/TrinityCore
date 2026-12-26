#!/usr/bin/env python3
"""why.py P.pkl FILE.sqlite...: how each press of our own defensives went out: the last `defensive_worth` choice of that spell within 2 s, the order it was cast by, else a row
of the rotation; per ability the count, what landed, what it took off, and the choice's flags."""
import pickle,sys,sqlite3,json,os,bisect,collections as C,statistics as S
P=[r for r in pickle.load(open(sys.argv[1],'rb'))]
W=C.defaultdict(list); O=C.defaultdict(list); K={}
for f in sys.argv[2:]:
    b=os.path.basename(f)[:-7]; c=sqlite3.connect(f)
    s0={i:s for i,s in c.execute('select instance_id,started_ms from keystone_run')}; inst={}
    for i,g in c.execute('select instance_id,guid from keystone_run r join keystone_member m on m.keystone_run=r.id'): inst[g]=i
    for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where type in('defensive_worth','defensive_order','guard_spent')"):
        if g not in inst: continue
        j=json.loads(p); i=inst[g]; (W if ty=='defensive_worth' else O)[f'{b}-{i}',g,j['spell']].append(((t-s0[i])/1000,ty,j))
R=C.defaultdict(list)
for k,rows in P:
    for r in rows:
        if r['k'] not in('own','absorb','group'): continue
        key=(k['name'],r['m'],r['b']); w=[x for x in W[key] if -2.5<=x[0]-r['t']<=.3]; o=[x for x in O[key] if -2.5<=x[0]-r['t']<=.5]
        why=[]
        if w:
            j=w[-1][2]; why='choice:'+('deadly' if j['deadly'] else 'endangered' if j['endangered'] else 'bar'); r['j']=j
        elif o: why=o[-1][1]
        else: why='row'
        R[r['n'],why].append(r); R['ALL',why].append(r)
for (n,w),v in sorted(R.items()):
    val=[r['off']+r['ab'] for r in v]; J=[r['j'] for r in v if 'j' in r]
    print(f"{n:24} {w:20} {len(v):5} hp {S.median([r['hp'] for r in v]):3.0f} landed8 {S.mean([r['l8'] for r in v]):4.0f} took {S.mean(val):5.1f} low(<10) {sum(x<10 for x in val)/len(v):.2f}"+(f" | loss {S.median([j['loss_pct'] for j in J]):.0f} bar {S.median([j['bar_pct'] for j in J]):.0f} ahead {S.median([j['ahead_pct'] for j in J]):.0f} lost {S.median([j['lost_pct'] for j in J]):.0f} hp {S.median([j['hp_pct'] for j in J]):.0f}" if J else ''))
