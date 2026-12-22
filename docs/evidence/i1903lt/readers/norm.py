"""norm.py EVENTS START_MS SECONDS : per ability the non-critical hit divided by the attacker's non-critical melee swing within 4 s (attack power, versatility and buffs cancel):
the log (unmitigated) at 1, 2-5 and 6-10 targets beside our dummies at 1 and 8, and the critical share."""
import sqlite3,json,sys,bisect,collections as C,statistics as st
N=sqlite3.connect('/tmp/lt-dbc.sqlite'); nm=lambda i:(N.execute('select Name from SpellName where ID=?',(i,)).fetchone() or ['Melee'])[0]
def norm(E): # E: (t s, spell, pet, noncrit, amount, who, crit)
    M=C.defaultdict(list)
    for t,s,p,nc,a,w in E:
        if s in(0,1) and not p and nc and a: M[w].append((t,a))
    for v in M.values(): v.sort()
    G=C.defaultdict(list); V={}
    for t,s,p,nc,a,w in sorted(E):
        k=(s,p,w)
        if k not in V or t-V[k][0]>.05: V[k]=[t,0];
        V[k][1]+=1; G[k].append([t,V[k],nc,a])
    out=C.defaultdict(lambda:C.defaultdict(list)); cr=C.defaultdict(list)
    for (s,p,w),L in G.items():
        m=M[w]; T=[x[0] for x in m]
        for t,v,nc,a in L:
            cr[(s,p)].append(not nc)
            if not nc or not a: continue
            i,j=bisect.bisect(T,t-4),bisect.bisect(T,t+4)
            if j>i: n=v[1]; out[(s,p)][1 if n==1 else 5 if n<=5 else 8 if n<=10 else 16].append(a/st.median(x[1] for x in m[i:j]))
    return out,cr
r=sqlite3.connect('/tmp/lt-ref.sqlite'); c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); a,S=int(sys.argv[2]),int(sys.argv[3]); n=dict(c.execute('select guid,name from bot')); O=C.defaultdict(list)
for t,g,p in c.execute("select t,guid,payload from event where t between ? and ? and feature='damage' and type='done'",(a,a+S*1000)):
    d=json.loads(p); b=n.get(g,'')
    if b.startswith(('Kedrel','Braev')): O[b[0]].append((t/1000,d.get('spell') or 0,bool(d.get('source_entry')),not d.get('crit'),d['amount'],b))
for sp,I in(('DeathKnight-Blood','K'),('Paladin-Holy','B')):
    R=[(t,0 if ab==1 else ab,bool(p),h==1,u or 0,'x') for t,ab,p,h,u in r.execute("select t,ab,pet>0,hit,unmit from ev where spec=? and kind='damage'",(sp,))]
    A,ca=norm(R); B,cb=norm(O[I]); print('##',sp)
    f=lambda D,k:' '.join(f"{st.median(D[k]) if D[k] else 0:7.2f}({len(D[k]):4})" for k in(1,5,8,16))
    for k in sorted(A,key=lambda k:-sum(sum(v) for v in A[k].values()))[:24]:
        print(f"{k[0]:8} {nm(k[0])[:22]:22} {'pet' if k[1] else '   '} log {f(A[k],0)} crit {sum(ca[k])/len(ca[k]):.2f} | ours {f(B[k],0)} crit {sum(cb[k])/max(1,len(cb[k])):.2f}")
