"""per blow of Nalorakk (Echoing Maul, Onslaught): what covered each member, logged kills against our +24 fights.
Reads logrows.pkl (cov.py) and ourrows.pkl (through ourcov.py's rows, with the marks hits of every key at +24)."""
import pickle,collections as C,io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    import cov,ourcov
MAUL=1242887; ONS=(1297793,)
SKIP={'DevAura','EarthSh','1277443','1307578','FrostSh','pot','1287770','SacWeap','BloodSh','','BarrFaith'}
AB={432607:'Bulwark',97463:'Rally'}
def slots(rows):          # [(src,t,member,spell,covers,took%,killed)] -> per src blows, grouped within 6 s
    by=C.defaultdict(list)
    for r in rows: by[r[0]].append(r)
    out=C.defaultdict(list)
    for src,l in by.items():
        for kind in('M','O'):
            n=0; last=None; cur=None
            for r in sorted((r for r in l if (r[3]==MAUL)==(kind=='M')),key=lambda r:r[1]):
                if last is None or r[1]-last>6: n+=1; cur=[]; out[kind,n].append((src,r[1],cur))
                last=r[1]; cur.append(r)
    return out
log=[]
for r in pickle.load(open('logrows.pkl','rb')):
    if r[3] not in(MAUL,)+ONS or r[2]=='DK' or not r[6]: continue
    m=r[6]; c={cov.COV[b] for b in r[8] if cov.COV.get(b)}-SKIP
    if any(100*v/m>=8 for s,v in r[9].items() if s==432607): c.add('Bulwark')
    log.append((r[0],r[1],r[2],r[3],c,100*r[4]/m,r[10]))
our=[]
for h in ourcov.H:
    c=set(h[7]); 
    if h[8].get(432607,0)>=8: c.add('Bulwark')
    our.append((h[0],h[1],h[2],h[3],c,h[4],h[9]))
L,O=slots(log),slots(our)
def fmt(blows):
    a=[]
    for w in('HP','ARM','ELE','SUB'):
        per={}
        for src,t,rs in blows:
            q=[r for r in rs if r[2]==w]
            if q: per[src]=(set().union(*(r[4] for r in q)),sum(r[5] for r in q),any(r[6] for r in q))
        if not per: a.append(f'{w} -'); continue
        n=len(per); cn=C.Counter(x for s,_,_ in per.values() for x in s)
        open_=sum(not s for s,_,_ in per.values()); d=sum(k for _,_,k in per.values())
        a.append(f"{w} {n}: "+', '.join(f'{k} {v}' for k,v in cn.most_common())+(f', open {open_}' if open_ else '')+(f', died {d}' if d else '')+f' (worst {max(p for _,p,_ in per.values()):.0f}%)')
    return a
for kind,name in(('M','Echoing Maul'),('O','Onslaught (three hits together)')):
    print('##',name)
    for k in sorted({x for x in list(L)+list(O) if x[0]==kind}):
        for tag,S in(('logs',L),('ours',O)):
            b=S.get(k,[])
            if b: print(f"{k[1]:2d} {tag} at {min(t for _,t,_ in b):.0f}-{max(t for _,t,_ in b):.0f}s, {len(b)} fights | "+' | '.join(fmt(b)))
