"""cloak.py: every Cloak of Shadows and Vanish of the logged Rogues in the whole key: second, seconds since the last one (the cooldown is 120 s less talents), what
struck or held the Rogue in the 3 s before and the 6 s after, and for the pack of the Avatar: when the last one before it and the next one after it were."""
import base,json,collections as C,pathlib,sys
m=base.MC();cache=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
RUNS=json.load(open('logs.json'));gaps=[];why=C.Counter();share=[]
for run in RUNS:
    r=m.resolve_ref(run,cache);pl=r.players();A,ab=r.master()
    R=[g for g,p in pl.items() if 'Rogue' in str(p['spec'])]
    if not R: continue
    S=base.log(run);av=[x[0] for x in S['dealt'] if x[3]==241869];lo,hi=min(av),max(av)
    end=m.__dict__.get('KEY_END',2000)
    try: ev=r.events('Casts','Friendlies',0,2000,check=False);tk=r.events('DamageTaken','Friendlies',0,2000,check=False)
    except Exception as e: print(run,'ERR',repr(e)[:200]);continue
    nm=lambda e:ab.get(e['abilityGameID'],e['abilityGameID'])
    for g in R:
        T=[(r.fs(e['timestamp']),e['abilityGameID']) for e in ev if e['type']=='cast' and e.get('sourceID')==g and e['abilityGameID'] in(31224,1856)]
        for sp,n in((31224,'Cloak'),(1856,'Vanish')):
            t=[x for x,s in T if s==sp];row=[]
            for i,x in enumerate(t):
                near=C.Counter(nm(e) for e in tk if e['type']=='damage' and e.get('targetID')==g and x-3<=r.fs(e['timestamp'])<=x+6)
                row.append(f"{x:.0f}"+('*' if lo<=x<=hi else '')+f"[{', '.join(f'{k}x{v}' for k,v in near.most_common(3))}]")
                if i: gaps.append((sp,x-t[i-1]))
                why[(n,near.most_common(1)[0][0] if near else 'nothing')]+=1
            b=[x for x in t if x<lo];a=[x for x in t if x>hi];print(run,pl[g]['spec'],n,len(t),f'Avatar {lo:.0f}-{hi:.0f}','last before',round(lo-b[-1]) if b else None,'next after',round(a[0]-hi) if a else None,row if n=='Cloak' else '')
import statistics as st
for sp in(31224,1856): v=sorted(x for s,x in gaps if s==sp);print(sp,'gaps',len(v),'min',v and round(v[0]),'median',v and round(st.median(v)),'p90',v and round(v[int(.9*len(v))]))
print(why.most_common(40))
