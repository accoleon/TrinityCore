"""buffs that begin inside a Bladestorm: the log's buff lists against our aura events; then Slayer's Strike after Fervor of Battle's Slam in the log"""
exec(open('ref20.py').read().split("A=float")[0])
import sqlite3,pickle,bisect
n=C.Counter();u=C.Counter()
for a,b in((0,205),(208,395),(505,730),(740,930),(910,1145),(1301,1398)):
    dm=sorted((r.fs(e['timestamp']),set((e.get('buffs') or '').strip('.').split('.'))) for e in r.events('DamageDone','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='damage' and e.get('buffs'))
    for t in [r.fs(e['timestamp']) for e in r.events('Casts','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='cast' and e['abilityGameID']==446035]:
        x=[z for q,z in dm if t<=q<t+4.6]
        if len(x)<5: continue
        al=set().union(*x)
        for s in set().union(*[z for q,z in dm if t-60<q<t+60]):
            if s in x[0]: continue
            n[s]+=1; u[s]+=s in al
c=sqlite3.connect('file:kd.sqlite?mode=ro',uri=True); N=C.Counter();V=C.Counter();k=0
for run,g,t in c.execute("select run_id,guid,t from event where run_id in(12,13,15) and type='cast_verified' and payload like '%\"spell\":446035,%'").fetchall():
    e=[(q,json.loads(p)) for q,p in c.execute("select t,payload from event where run_id=? and guid=? and type='aura' and t between ? and ?",(run,g,t-1200,t+4300))]
    k+=1; ap=[q for q,d in e if d['spell']==446035 and d['what']=='apply']
    if ap: V.update({str(d['spell']) for q,d in e if d['what']=='apply' and q>ap[-1]+100})
print('ours: Bladestorms',k)
for s in sorted(u,key=lambda s:-u[s]/n[s]):
    if u[s]>=3: print(s,'log began inside',u[s],'of',n[s],'| ours',V.get(s,0))
ev=pickle.load(open('refdmg.pkl','rb')); cs=pickle.load(open('refcast.pkl','rb')); SS=sorted({t for t,s,*_ in ev if s==445579})
for sp in(1464,1269383):
    pr=[t for t,s,*_ in cs if s==sp]; h=sorted({round(t,2) for t,s,*_ in ev if s==sp}); f=[t for t in h if not any(abs(t-p)<.12 for p in pr)]; m=[]
    for t in f:
        if not m or t-m[-1]>.1: m.append(t)
    H=C.Counter(int((q-t)*20)/20 for t in m for q in SS[bisect.bisect_left(SS,t-.6):bisect.bisect_right(SS,t+.7)])
    print('Fervor of Battle',sp,len(m),'Slayer\'s Strike lag',dict(sorted(H.items())))
