"""Lost seconds above the logs' by phase of the trash time: Idle share while the tank draws a gather (first contact to its stand) and after it, logs and ours; and per 5 s since the first contact."""
from gaps import *
r,o=pickle.load(open(W/'gaps.pkl','rb'))
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); P={}
for rid in sorted({x['run'] for x in r}):
    try: rf=mpc.resolve_ref(rid,cache)
    except mpc.Fail:
        d=json.load(open(ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); rf=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
    P[rid]=[(g['contact'],g['stand'],g['creatures']) for g in mpc.ref_gathers(rf,1) if g['stand'] and g['stand']-g['contact']<60]
    print(rid,[(round(a),round(b-a),n) for a,b,n in P[rid]][:14])
D=[]
OC=C.defaultdict(list)
for x in o:
    if 'ch' in x: pass
import sqlite3,bisect,math
exec(open(W/'draw.py').read().split("for x in o:")[0].split("r,o=pickle.load(open('gaps.pkl','rb')); ")[1])
for x in o:
    k=(x['run'],x['party'])
    if k in OC: continue
    ph=party(x)[1]; OC[k]=[]
    for i,(t,q) in enumerate(ph):
        if q=='begin':
            e=next((u for u,z in ph[i+1:] if z!='begin'),None)
            if e and e-t<90: OC[k].append((t,e,0))
from cause import prep,causes
A=C.Counter();I=C.Counter();D={}
def cut(iv):
    out=[];e=-1e9
    for a,b in sorted(iv):
        a=max(a,e)
        if b>a: out.append((a,b)); e=b
    return out
def ov(iv,p,q): return sum(max(0,min(b,q)-max(a,p)) for a,b in iv)
for nm,L in (('log',r),('our',o)):
    for x in L:
        if x['spec']=='Subtlety' or not(x['sec'][0]=='g' or x['sec']=='trash') or x['alive']<5: continue
        ch=P[x['run']] if nm=='log' else OC[x['run'],x['party']]
        wind=cut([(a,b) for a,b,_,l in prep(x)[0] if l.startswith('shelter')]) if nm=='our' else []
        dr=cut([(a,b) for a,b,_ in ch]); st=cut([(b,b+20) for a,b,_ in ch])
        lo,hi=x['lo'],x['hi']; f=x['alive']/(hi-lo)
        marks=sorted({lo,hi,*[t for iv in(wind,dr,st) for ab in iv for t in ab if lo<t<hi]})
        for p,q in zip(marks,marks[1:]):
            m=(p+q)/2; ph='wind' if ov(wind,m,m+.01)>0 else 'draw' if ov(dr,m,m+.01)>0 else 'fight'
            A[x['spec'],ph,nm]+=(q-p)*f; I[x['spec'],ph,nm]+=sum(max(0,min(q,h)-max(p,g)) for g,h in x['gaps'])
        if nm=='our': D.setdefault(x['spec'],[0,0]); D[x['spec']][0]+=x['dmg']; D[x['spec']][1]+=x['alive']
T=C.Counter()
for sp in D:
    dps=D[sp][0]/D[sp][1]/1e6; tl=sum(A[sp,p,'log'] for p in('draw','fight')); il=sum(I[sp,p,'log'] for p in('draw','fight'))/tl
    for ph in('draw','wind','fight'):
        a=A[sp,ph,'our'];
        if not a: continue
        i=I[sp,ph,'our']/a; l=I[sp,ph,'log']/A[sp,ph,'log'] if A[sp,ph,'log'] else I[sp,'fight','log']/A[sp,'fight','log']
        ex=(i-l)*a*dps; T[ph]+=ex; print(f"{sp:9} {ph:9} ours {a:6.0f} s idle {100*i:3.0f} %  log {100*l:3.0f} %  above the logs {ex:6.0f} M   share of time ours {100*a/sum(A[sp,q,'our'] for q in('draw','wind','fight')):.0f} log {100*A[sp,ph,'log']/tl:.0f} %")
    a=sum(A[sp,q,'our'] for q in('draw','wind','fight')); i=sum(I[sp,q,'our'] for q in('draw','wind','fight'))/a; T['all']+=(i-il)*a*dps
    print(f"{sp:9} all       idle {100*i:.1f} log {100*il:.1f}  above {(i-il)*a*dps:.0f} M")
print({k:round(v) for k,v in T.items()})
