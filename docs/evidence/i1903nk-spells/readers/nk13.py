from split import *
# hero tree, targets and hits in point 3 specs
R={r:refside(r) for r in("24953478","24460440","23351536")}; new=pickle.load(open(sys.argv[1],"rb"))
def rows(o,m,a,N):
    t=defaultdict(lambda:[0,0,set(),0,0]); last={}
    for h in o['hits']:
        if h[1]!=m or not a<=h[0]<a+60: continue
        k=nm(h[2],N); r=t[k]; r[0]+=h[3]; r[1]+=1
        r[2].add((h[2],round(h[0],1)))
        if not h[6]: r[3]+=h[3]; r[4]+=1
    return t
for run,spec in(("24953478","Druid-Guardian"),("23351536","Druid-Guardian"),("24460440","Monk-Brewmaster"),("24460440","Paladin-Holy"),("24953478","Paladin-Holy")):
    r=R[run]; N=r['names']; S=set(r['members'].values())
    rm=next(a for a,s in r['members'].items() if s==spec); L=rows(r,rm,stack0(r['hits']),N)
    O=[rows(o,next(a for a,s in o['members'].items() if s==spec),stack0(o['hits']),N) for o in new if set(o["members"].values())==S and stack0(o["hits"]) is not None]; k=len(O)
    lt=sum(x[0] for x in L.values())/60e3; ot=sum(sum(x[0] for x in t.values()) for t in O)/k/60e3
    print(f"\n{spec} {run}: log {lt:.0f}k/s ours {ot:.0f}k/s  {ot/lt:.2f}")
    keys=set(L)|set().union(*[set(t) for t in O])
    f=lambda a,b:a/b if b else 0
    def agg(x): 
        z=[t[x] for t in O if x in t]; return (sum(i[0] for i in z)/k/60e3,sum(i[1] for i in z)/k,sum(len(i[2]) for i in z)/k,f(sum(i[3] for i in z),sum(i[4] for i in z))/1e3)
    out=[]
    for x in keys:
        l=L[x] if x in L else [0,0,set(),0,0]; o=agg(x)
        out.append((o[0]-l[0]/60e3,x,l[0]/60e3,o[0],l[1],o[1],f(l[1],len(l[2])),f(o[1],o[2]),f(l[3],l[4])/1e3,o[3]))
    print(f"{'spell':26}{'gap k/s':>8}{'log k/s':>8}{'ours':>7}{'hits':>6}{'ours':>7}{'tgt/hit':>8}{'ours':>6}{'nc k':>7}{'ours':>7}")
    out.sort(reverse=True)
    for z in out[:9]+out[-3:]: print(f"{z[1][:25]:26}{z[0]:8.1f}{z[2]:8.1f}{z[3]:7.1f}{z[4]:6}{z[5]:7.1f}{z[6]:8.1f}{z[7]:6.1f}{z[8]:7.1f}{z[9]:7.1f}")
