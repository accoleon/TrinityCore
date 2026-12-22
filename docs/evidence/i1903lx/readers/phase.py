"""Idle share while the tank draws a gather (first contact to its stand) and after it, logs and ours; and per 5 s since the first contact."""
from gaps import *
r,o=pickle.load(open(W/'gaps.pkl','rb'))
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); P={}
for rid in sorted({x['run'] for x in r}):
    try: rf=mpc.resolve_ref(rid,cache)
    except mpc.Fail:
        d=json.load(open(ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); rf=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
    P[rid]=[(g['contact'],g['stand'],g['creatures']) for g in mpc.ref_gathers(rf,8) if g['stand'] and g['stand']-g['contact']<60]
    print(rid,[(round(a),round(b-a),n) for a,b,n in P[rid]][:14])
D=[]
OC=C.defaultdict(list)
for x in o:
    if 'ch' in x: pass
for db in ('ks.sqlite','ky.sqlite'):
    ob=mpc.Ours(f'{W/db}')
    for p in ob.parties():
        for c,v in p.chains().items():
            if v['begin'] and v['stand'] and v['pack']>=8 and v['stand']-v['begin']<90000: OC[f'{db[:2]}{p.run}',p.suffix].append(((v['begin']-p.start)/1000,(v['stand']-p.start)/1000,v['pack']))
A=C.Counter();I=C.Counter();n=C.Counter();dm=C.Counter()
for nm,L in (('log',r),('our',o)):
    for x in L:
        for a,b,k in (P[x['run']] if nm=='log' else OC[x['run'],x['party']]):
            for ph,p,q in (('draw',a,b),('stand+20',b,b+20)):
                p=max(p,x['lo']);q=min(q,x['hi'])
                if q-p<1: continue
                f=x['alive']/(x['hi']-x['lo'])
                if f<.9: continue
                A[x['spec'],ph,nm]+=q-p; n[x['spec'],ph,nm]+=1; I[x['spec'],ph,nm]+=sum(max(0,min(q,h)-max(p,g)) for g,h in x['gaps'])
for k in sorted(A): print(k,n[k],f"{A[k]:.0f}s idle {100*I[k]/A[k]:.0f}%  mean {A[k]/n[k]:.1f}s")
