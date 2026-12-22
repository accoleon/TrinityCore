from classify import *
X=load()
for x in X:
    if group(x)!='creature melee, tank alive' : continue
    g={q['source_guid'] for a,q in hits(x,6) if q['spell']==0}; last=max((a,q) for a,q in [(a,q['source_guid']) for a,q in hits(x,6) if q['spell']==0]) if g else None
    big=[(a,q) for a,q in hits(x,6) if q['spell']==0]; big.sort(key=lambda e:-(e[1]['damage']+e[1]['absorbed'])); kg=big[0][1]['source_guid']; low=int(kg.split('-')[-1],16)
    seen=None; firstany=None; prov=[]; swings=[]; asked=[]
    for a,ro,k,px,py,z,q in x['W']:
        T=round((a-x['t'])/1000,1)
        if a>x['t']+100: break
        s=q.get('spell')
        if ro=='tank' and s==115546: prov.append((T,k.split('.')[-1],q.get('target_entry'),(q.get('why') or '')[:40]))
        if ro=='tank' and k=='Combat.target.assist' and q['what']=='attack' and 'Kukokarn' in (q.get('aided') or ''): asked.append((T,q['target'][:18]))
        if k=='Combat.damage.taken' and q['source_guid']==kg and q['spell']==0: swings.append((T,ro))
    print(f"#{x['n']} {order(x)} {big[0][1]['source']} swings {swings[-5:]} | tank asked {asked[-4:]} | provoke {prov[-5:]}")
