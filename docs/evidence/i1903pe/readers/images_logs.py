#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Mirror Image 55342 in the stored logs: every press, how long its aura and its images stand, what the images cast and strike, and the share of the
unmitigated damage the mage takes with and without the aura."""
import sys, importlib.machinery, importlib.util, collections, re, glob, os, statistics as st
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
runs=sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json'))
hits=[];stand=[];nimg=collections.Counter();gaps=[];red=collections.defaultdict(lambda:[[],[]])
for ref in runs:
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException as e: continue
    mages=[a for a,p in P.items() if p['cls']=='Mage']
    if not mages: continue
    ev=lambda d,h='Friendlies': r.events(d,h,extra_ok=True,check=False)
    cs=ev('Casts'); bf=ev('Buffs'); dd=ev('DamageDone'); dt=ev('DamageTaken')
    end=max((r.fs(e['timestamp']) for e in cs),default=0)
    for a in mages:
        press=[r.fs(e['timestamp']) for e in cs if e.get('abilityGameID')==55342 and e.get('sourceID')==a and e['type']=='cast']
        pets={i for i,x in act.items() if x.get('petOwner')==a and 'Mirror' in (x.get('name') or '')}
        au=[(r.fs(e['timestamp']),e['type']) for e in bf if e.get('abilityGameID')==55342 and e.get('targetID')==a]
        print(ref,P[a]['spec'],f'fight {end:.0f} s presses',[round(x,1) for x in press],'image actors',len(pets),[act[p].get('gameID') for p in pets])
        for t in press:
            off=[x for x,k in au if k=='removebuff' and x>t+.2]
            life=off[0]-t if off else None
            I=collections.defaultdict(list)
            for e in cs:
                if e.get('sourceID') in pets and t-1<=r.fs(e['timestamp'])<=t+60: I[(e['sourceID'],e.get('sourceInstance',1))].append((round(r.fs(e['timestamp'])-t,2),e['type'],ab.get(e['abilityGameID']),e['abilityGameID']))
            D=[(r.fs(e['timestamp'])-t,e['amount']+e.get('absorbed',0),e.get('hitType'),e['abilityGameID']) for e in dd if e.get('sourceID') in pets and t-1<=r.fs(e['timestamp'])<=t+60]
            # hits on the mage in the window, from others
            H=[round(r.fs(e['timestamp'])-t,1) for e in dt if e.get('targetID')==a and t<=r.fs(e['timestamp'])<=t+42 and not e.get('tick')]
            print(f'   press {t:.1f} aura {life if life is None else round(life,1)} images {len(I)} last cast',{k[1]:v[-1][0] for k,v in I.items()},'casts',{k[1]:sum(x[1]=="cast" for x in v) for k,v in I.items()},'hits',len(D),'mean',round(st.mean(x[1] for x in D if x[2]==1)) if any(x[2]==1 for x in D) else None,'spells',collections.Counter(x[3] for x in D),'direct hits on the mage',H[:8])
            if I and len(hits)<2: print('     ',list(I.values())[0][:12]); hits.append(1)
        iv=[(t,min([x for x,k in au if k=='removebuff' and x>t+.2],default=t)) for t in press]
        for e in dt:
            if e.get('targetID')!=a or not e.get('unmitigatedAmount'): continue
            t=r.fs(e['timestamp']); q=(e['amount']+e.get('absorbed',0)+e.get('overkill',0))/e['unmitigatedAmount']
            red[(ref,e.get('abilityGameID'))][any(x<=t<=y for x,y in iv)].append(q)
R=[]
for k,(o,i) in red.items():
    if len(o)>=3 and len(i)>=2: R.append((st.median(i)/st.median(o) if st.median(o) else 0,k,len(o),len(i)))
R.sort(); print('taken share of the unmitigated amount, with / without the aura, by log and spell:'); [print('  ',round(x[0],3),x[1],x[2:]) for x in R]
if R: print('median ratio',round(st.median(x[0] for x in R),3),'of',len(R))
