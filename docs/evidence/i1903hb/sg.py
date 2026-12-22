"""Surging Totem in the references with a Restoration Shaman: casts of Surging Totem, Totemic Projection, Totemic Recall; every Acid Rain hit against the target's first event; Acid Rain hits on a creature that had no earlier event (first event is the Acid Rain)"""
import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
first_by=Counter();n=0
for x,l in sorted(RUNS.items(),key=lambda k:-k[1]):
    try: r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x)
    except BaseException as e: print(x,'skip',repr(e)[:60]);continue
    sh=[p for p,i in pl.items() if 'Shaman-Restoration' in i['spec']]
    if not sh: continue
    n+=1
    names=Counter((ab.get(e['abilityGameID']),e['abilityGameID']) for e in ca if own(e['sourceID']) in sh and e['type']=='cast' and any(w in str(ab.get(e['abilityGameID'])) for w in('Totem','Projection','Recall','Healing Rain','Downpour')))
    acid=[e for e in de if 'Acid Rain' in str(ab.get(e.get('abilityGameID')))]
    first={};last={};gaps=[]
    for e in sorted(df+de+ce,key=lambda e:e['timestamp']):
        for s in('source','target'):
            k=(e.get(s+'ID'),e.get(s+'Instance') or 1)
            if own(k[0]) in pl or not act.get(k[0],{}).get('gameID'): continue
            if k not in first: first[k]=(e['timestamp'],e.get('abilityGameID'),e)
            last[k]=e['timestamp']
    fa=[(act[k[0]]['name'],r.fs(v[0])) for k,v in first.items() if 'Acid Rain' in str(ab.get(v[1]))]
    first_by.update(str(ab.get(v[1])) for v in first.values())
    print(x,l,dict(names),'acid hits',len(acid),'creatures first struck by Acid Rain',len(fa),'of',len(first),[(a,round(b)) for a,b in fa][:12])
print(n,'runs');print(first_by.most_common(14))
