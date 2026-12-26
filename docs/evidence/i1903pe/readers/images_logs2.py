#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Mirror Image in the stored logs, second reading: when each image strikes after the press (images by source instance), its intervals, what ends an image,
and the mage's hits with and without aura 55342 under the same other auras (the log's `buffs` field)."""
import sys, importlib.machinery, importlib.util, collections, re, glob, os, statistics as st
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
runs=sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/*/*.json'))
seen=set();iv=[];first=[];last=[];pair=collections.defaultdict(lambda:collections.defaultdict(list)); shown=0; rates=[]
for ref in runs:
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException as e: continue
    for a in [a for a,p in P.items() if p['cls']=='Mage']:
        ev=lambda d,h='Friendlies': r.events(d,h,extra_ok=True,check=False)
        cs=ev('Casts'); dd=ev('DamageDone'); dt=ev('DamageTaken'); de=ev('Deaths')
        press=[r.fs(e['timestamp']) for e in cs if e.get('abilityGameID')==55342 and e.get('sourceID')==a and e['type']=='cast']
        if not press: continue
        T=[r.fs(e['timestamp']) for e in cs]; rates.append((ref,P[a]['spec'],len(press),round(len(press)/(max(T)/60),2),[round(y-x) for x,y in zip(press,press[1:])]))
        pets={i for i,x in act.items() if x.get('petOwner')==a and x.get('gameID')==31216}
        for t in press:
            I=collections.defaultdict(list); tg=collections.defaultdict(set)
            for e in dd:
                x=r.fs(e['timestamp'])-t
                if e.get('sourceID') in pets and 0<=x<=60: I[e.get('sourceInstance',1)].append(round(x,1)); tg[round(x,1)].add((e.get('targetID'),e.get('targetInstance')))
            for k,v in I.items(): first.append(v[0]); last.append(v[-1]); iv+= [round(y-x,1) for x,y in zip(v,v[1:])]
            hit=[round(r.fs(e['timestamp'])-t,1) for e in dt if e.get('targetID')==a and 0<=r.fs(e['timestamp'])-t<=16 and not e.get('tick')]
            print(ref,round(t),'images',{k:(len(v),v[0],v[-1]) for k,v in sorted(I.items())},'direct hits on the mage',hit[:12])
        for e in dt:
            if e.get('targetID')!=a or not e.get('unmitigatedAmount') or 'buffs' not in e: continue
            b=set(x for x in e['buffs'].split('.') if x); on='55342' in b; b.discard('55342')
            q=(e['amount']+e.get('absorbed',0)+e.get('overkill',0))/e['unmitigatedAmount']
            pair[(ref,e['abilityGameID'],frozenset(b))][on].append(round(q,4))
print('strike intervals',collections.Counter(round(x*2)/2 for x in iv).most_common(8),'median',st.median(iv))
print('first strike median',st.median(first),'last strike median',st.median(last),'max',max(last),'images',len(last))
print('presses a minute'); [print('  ',x) for x in rates]
print('same spell, same other auras: taken share without and with 55342')
n=0
for k,v in pair.items():
    if v[True] and v[False]:
        n+=1; print('  ',k[0],k[1],'without',st.median(v[False]),len(v[False]),'with',st.median(v[True]),len(v[True]),'ratio',round(st.median(v[True])/st.median(v[False]),3) if st.median(v[False]) else None)
