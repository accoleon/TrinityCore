"""cause.py: every tenth second of the idle spans of 6 s and more given to what the tank did: it walks (faster than 2 yd/s; before the pick or after it), or it stands under the lane whose hold row is open (shelter, patrol, member, prepull, passage, crossing), else beside the fallen pack (stand after the kill) or with no lane named.
usage: cause.py <sqlite> <spans.txt> [detail]"""
import sqlite3,json,sys,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=c.execute('select max(run_id) from run').fetchone()[0]; nm=dict(c.execute('select guid,name from bot')); st={}
for t,p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone' order by t",(R,)):
    p=json.loads(p)
    if p.get('result')=='running': st.setdefault(p['group'],t)
suf={1:'aa',2:'ab',3:'ac',4:'ad',5:'ba',6:'bb',7:'bc',8:'bd'}; tot=C.defaultdict(C.Counter); D=[]; sp=C.defaultdict(list)
for l in open(sys.argv[2]).read().split('idle spans of 6 s')[1].split('\n')[1:]:
    if not l: continue
    a=[x.strip() for x in l.split('|')]; k=int(a[0][-1]); s=float(a[1]); n=float(a[2]); T=st[[g for g in st if g.endswith(str(k))][0]]
    tank=[g for g,x in nm.items() if x.startswith('Kedrel') and x.endswith(suf[k])][0]
    E=[((t-T)/1000,f,ty,x,y,json.loads(p)) for t,f,ty,x,y,p in c.execute("select t,feature,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? order by t,id",(R,tank,T+(s-60)*1000,T+(s+n+2)*1000))]
    P=[(e[0],e[3],e[4]) for e in E if e[3]]; Q=[P[0]]
    for q in P[1:]:
        if q[0]-Q[-1][0]>=.4: Q.append(q)
    W=[(u[0],v[0],((u[1]-v[1])**2+(u[2]-v[2])**2)**.5) for u,v in zip(Q,Q[1:])]
    H=C.defaultdict(list); on={}
    def op(w,t): on.setdefault(w,t)
    def cl(w,t):
        if w in on: H[w].append((on.pop(w),t))
    pick=None
    for t,f,ty,x,y,q in E:
        r=q.get('result') or q.get('phase') or ''
        if ty=='regroup': op('member' if 'crossing' not in q.get('why','') else 'crossing',t) if r=='holding' else [cl('member',t),cl('crossing',t)] if r in('gathered','gave_up') else 0
        if ty=='patrol_pass': op('patrol',t) if r=='holds' else cl('patrol',t)
        if f=='shelter': op('wind',t) if (ty=='leave' and r=='hold') or r=='seek' else cl('wind',t) if ty=='leave' or r=='calm' else 0
        if ty=='prepull': op('countdown',t) if r in('started','waits_for_member') else cl('countdown',t) if r=='pull' else 0
        if ty=='means': op('passage',t)
        if ty=='step' and r!='x' and q.get('step')=='walk': cl('passage',t)
        if f=='recovery' or f=='wipe': op('wipe',t) if r!='resume' and ty!='resume' else cl('wipe',t)
        if ty=='healer_hold': op('healer',t) if r=='held' else cl('healer',t)
        if ty=='pull' and r=='pulling': pick=t; cl('patrol',t); cl('member',t); cl('wipe',t); cl('healer',t)
    for w in list(on): cl(w,s+n)
    lastkill=max([e[0] for e in E if e[2]=='kill' and e[0]<=s+1] or [s]); me=C.Counter(); x=s
    while x<s+n:
        w=next((w for w in W if w[0]<=x<w[1]),None); d=(w[2]/(w[1]-w[0]) if w else 0)
        if d>2: h='walk after the pick' if pick and x>=pick else 'walk before the pick'; sp[a[0]].append(min(d,30))
        else: h=next((('stand: '+v) for v in('wind','wipe','patrol','member','crossing','healer','countdown','passage') if any(p<=x<=q for p,q in H[v])),None) or ('stand: the 5 s after the last kill' if x-lastkill<5 else 'stand: no lane named')
        me[h]+=.1; x+=.1
    tot_=tot[a[0]]; tot_.update(me); D.append(f"{a[0]} {s:.0f}+{n:.0f} | "+', '.join(f"{w} {v:.0f}" for w,v in me.most_common(5) if v>=1))
K=sorted(tot); print('cause |',' | '.join(K),'| sum')
for w in sorted({w for v in tot.values() for w in v},key=lambda w:-sum(tot[k][w] for k in K)): print(w,'|',' | '.join('%.0f'%tot[k][w] for k in K),'| %.0f'%sum(tot[k][w] for k in K))
print('median walk yd/s |',' | '.join('%.1f'%sorted(sp[k])[len(sp[k])//2] for k in K))
if len(sys.argv)>3: print('\n'.join(D))
