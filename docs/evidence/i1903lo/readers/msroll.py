import pickle,collections as C,bisect,sqlite3,json
def rate(U,S,lo,hi): return len(U),sum(bisect.bisect_right(S,t+hi)>bisect.bisect_left(S,t+lo) for t in U)
def merge(ts):
    m=[]
    for t in sorted(ts):
        if not m or t-m[-1]>.06: m.append(t)
    return m
def split(ms,bl): 
    i=[]; p=[]
    for t in ms:
        k=bisect.bisect_left(bl,t-.03); (i if k<len(bl) and bl[k]<=t+.03 else p).append(t)
    return p,i
ev=pickle.load(open('refdmg.pkl','rb')); SS=sorted({t for t,s,*_ in ev if s==445579})
bl=merge(t for t,s,*_ in ev if s==50622); p,i=split(merge(t for t,s,*_ in ev if s==12294),bl)
print('log pressed Mortal Strike',rate(p,SS,.42,.58),'Unhinged',rate(i,SS,.42,.58),'strikes without Mortal Strike',rate([t for t in bl if not any(abs(t-x)<.03 for x in i)],SS,.42,.58))
c=sqlite3.connect('file:kd.sqlite?mode=ro',uri=True); T=C.Counter(); lens=C.Counter()
for run,gd in c.execute("select distinct run_id,guid from event where run_id in(12,13,15) and type='engage' and payload like '%\"entry\":244889%'").fetchall():
    e=[]
    for t,q in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='done'",(run,gd)):
        d=json.loads(q)
        if d.get('target_entry')!=225982: e.append((t/1000,d.get('spell') or 1))
    S=sorted(t for t,s in e if s==445579)
    if not S: continue
    b=merge(t for t,s in e if s==50622); p,i=split(merge(t for t,s in e if s==12294),b)
    for n,u in(('pressed',p),('Unhinged',i)): a,g=rate(u,S,-.001,.06); T[n]+=a; T[n+' followed']+=g
print('ours',dict(T))
