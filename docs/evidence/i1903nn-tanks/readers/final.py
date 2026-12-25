# every specialization's stacked 60 s and spells, deaths to a second: final.py <set.pk/.sqlite base> <nf base> [nk base]
from split import *
import statistics as st, sqlite3
B=sys.argv[1]; NFb=sys.argv[2]; NKb=sys.argv[3] if len(sys.argv)>3 else None
load=lambda b:pickle.load(open(b+'.pk','rb')); O,NF=load(B),load(NFb); NK=load(NKb) if NKb else []
TANKS=("Druid-Guardian","Monk-Brewmaster","Paladin-Holy")
who=lambda o,s:next(g for g,x in o['members'].items() if x==s)
tot=lambda o,m,a:sum(h[3] for h in o['hits'] if h[1]==m and a<=h[0]<a+60)/6e4
def swings(H):
    n=0;last=None
    for h in H:
        k=(h[2],h[7])
        if last is None or h[0]-last[0]>0.05 or k!=last[1] or h[5] in last[2]: n+=1; last=[h[0],k,{h[5]}]
        else: last[2].add(h[5])
    return n
def rows(o,m,a,lo=0,hi=60):
    T=defaultdict(list)
    for h in o['hits']:
        if h[1]==m and a+lo<=h[0]<a+hi: T[nm(h[2],N)].append(h)
    return T
def stat(L):
    H=[h for x in L for h in x]; nc=[h[3] for h in H if not h[6]]
    return sum(h[3] for h in H)/len(L)/6e4,len(H)/len(L),(sum(nc)/len(nc)/1e3 if nc else 0),len(H)/max(1,sum(swings(x) for x in L)),(100*sum(h[6] for h in H)/max(1,len(H))),(sum(h[3] for h in H)/len(H)/1e3 if H else 0)
res=[]
for run in("24953478","23351536","24460440","23320902"):
    R=refside(run); N=R['names']; S=set(R['members'].values()); a=stack0(R['hits']); f=lambda X:[o for o in X if set(o['members'].values())==S and stack0(o['hits']) is not None]
    K=f(O); print(f"\n# {run} log stand {a} keys {[(o['label'],stack0(o['hits'])) for o in K]}")
    for rm,spec in sorted(R['members'].items(),key=lambda x:x[1]):
        L=tot(R,rm,a); g=lambda X:[tot(o,who(o,spec),stack0(o['hits'])) for o in f(X)]
        v,nf,nk=g(O),g(NF),g(NK); md=st.median(v) if v else 0
        print(f"{spec:20} log {L:6.0f} ours {[round(x) for x in v]} median {md:5.0f} ratio {md/L:.2f} worst {min(v)/L if v else 0:.2f} | nf-window {[round(x) for x in nf]} median {st.median(nf) if nf else 0:.0f} | nk {[round(x) for x in nk]}")
    for spec in TANKS+("Warlock-Demonology","Shaman-Enhancement"):
        if spec not in S or not K: continue
        rm=who(R,spec); L=rows(R,rm,a); W=rows(R,rm,0,-20,900); T=[rows(o,who(o,spec),stack0(o['hits'])) for o in K]
        tl=sum(h[3] for x in L.values() for h in x)/6e4; to=sum(h[3] for t in T for x in t.values() for h in x)/6e4/len(T)
        print(f"\n{spec}: spell | log k/s hits nc tgt crit | whole log nc tgt | ours k/s hits nc tgt crit | nc and tgt over log")
        for k in sorted(set(L)|{x for t in T for x in t},key=lambda k:-sum(h[3] for t in T for h in t.get(k,[]))):
            l,w,o=stat([L.get(k,[])]),stat([W.get(k,[])]),stat([t.get(k,[]) for t in T])
            if max(l[0]/tl,o[0]/to)<.02: continue
            b=l if l[1]>=5 else w; big=o[0]/to>=.05; r1=o[2]/b[2] if b[2] else 0; r2=o[3]/b[3] if b[3] else 0
            print(f"{k[:30]:31}{l[0]:6.1f}{l[1]:6.0f}{l[2]:7.1f}{l[3]:5.1f}{l[4]:4.0f} |{w[2]:7.1f}{w[3]:5.1f} |{o[0]:6.1f}{o[1]:6.0f}{o[2]:7.1f}{o[3]:5.1f}{o[4]:4.0f} | {r1:.2f} {r2:.2f} {('ok' if .67<=r1<=1.5 else 'OUT') if big else ''}")
        print()
for lab,X,b in(('nf-window',NF,NFb),('this set',O,B)):
    db=sqlite3.connect(b+'.sqlite')
    for s in(120,130):
        n=[(o['label'],sum(1 for _ in db.execute(f"select 1 from event_row where feature='death' and type='died' and guid in ({','.join(map(str,o['members']))}) and t between ? and ?",(o['start'],o['start']+s*1000)))) for o in X]
        print('deaths to second',s,lab,'keys',len(n),'sum',sum(x[1] for x in n),[x for x in n if x[1]])
