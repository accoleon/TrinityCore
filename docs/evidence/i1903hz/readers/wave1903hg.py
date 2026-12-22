# Per party after The Hoardmonger: the Sentinel pull, wipes (all five dead), first deaths, shelter picks, creatures off the route woken, Pulverize and Cryo Surge; per set: damage taken a fight second by ability.
# usage: [SETS=json] wave1903hg.py ; a party's window ends at the Sentinel pull, its second wipe or 900 s
from common import *
NAME={1240280:'Pulverize',1241464:'Glacial Tomb',1239871:'Cryo Surge',1296519:'Rumbling Ward',1252825:'Harsh Winds',1265400:'Frostfang bleed',0:'melee'}
tot=collections.defaultdict(lambda:collections.defaultdict(float)); sec=collections.Counter(); rows=[]
for P in parties():
    end=min(P.e,P.o+900000)
    dth=P.ev("feature='death' and type='died'",b=end)
    # wipes: deaths until every member has died with no 60 s pause
    wipes=[]; dead={}
    for t,g,x,y,ty,p in dth:
        if dead and t-max(dead.values())>60000: dead={}
        dead[g]=t
        if len(dead)==5: wipes.append((min(dead.values()),t)); dead={}
        if len(wipes)==2: end=t; break
    dth=[d for d in dth if d[0]<=end]
    tk=[r for r in P.ev("feature='damage' and type='taken'",b=end) if r[5]['source_entry'] and r[5]['source']!='Sentinel of Winter']
    fs=len({r[0]//1000 for r in tk}); sec[P.set]+=fs
    pul=collections.defaultdict(list)
    for t,g,x,y,ty,p in tk:
        role='tank' if g==P.tank else 'others'; k=NAME.get(p['spell'],None)
        if k: tot[P.set][k,role]+=p['damage']/p['max_hp']*100
        else: tot[P.set]['other spells',role]+=p['damage']/p['max_hp']*100
        if p['spell']==1240280: pul[t//1500].append((P.names[g][:4],round(p['damage']/p['max_hp']*100)))
    eng=P.ev("feature='pull' and type='engaged'",b=end)
    off=collections.Counter(); seen=set()
    for t,g,x,y,ty,p in eng:
        if p['spawn_id'] and p['spawn_id'] not in route and p['guid'] not in seen: seen.add(p['guid']); off[p['name']]+=1
    last={}
    for t,g,x,y,ty,p in eng:
        r=route.get(p['spawn_id'],0)
        if r: last.setdefault(r,round((t-P.o)/1000))
    sh=collections.Counter((p['index'],p['via']) for t,g,x,y,ty,p in P.ev("feature='shelter' and type='target' and json_extract(payload,'$.result')='picked'",b=end))
    n=collections.Counter(NAME.get(r[5]['spell'],'x') for r in tk)
    print(f"{P.set} {P.suf}: {'Sentinel %d s'%((P.sp-P.o)/1000) if P.sp and P.sp<=end else 'no Sentinel'}, window {(end-P.o)/1000:.0f} s, wipes {[(round((a-P.o)/1000),round((b-P.o)/1000)) for a,b in wipes]}, deaths {len(dth)} {[(round((d[0]-P.o)/1000),P.names[d[1]][:4]) for d in dth][:12]}")
    print(f"    first engaged of route pulls {last}; off the route {dict(off)}; Pulverize hits {sum(map(len,pul.values()))} {list(pul.values())}; Cryo Surge hits {n['Cryo Surge']}; Harsh Winds {n['Harsh Winds']}; shelters {dict(sh)}")
    rows.append((P.set,(P.sp-P.o)/1000 if P.sp and P.sp<=end else None,len(wipes),len(dth),sum(map(len,pul.values())),sum(off.values())))
print()
for st in dict.fromkeys(r[0] for r in rows):
    R=[r for r in rows if r[0]==st]; a=[r[1] for r in R if r[1]]
    print(f"{st}: parties {len(R)}, at the Sentinel {len(a)} ({sorted(map(round,a))}), wipes {sum(r[2] for r in R)}, without a wipe {sum(r[2]==0 for r in R)}, deaths {sum(r[3] for r in R)}, Pulverize hits {sum(r[4] for r in R)}, off-route creatures {sum(r[5] for r in R)}, fight s {sec[st]}")
print('\ndamage taken a fight second, percent of maximum health (all four others together)')
K=sorted({k for d in tot.values() for k in d},key=str)
print(f"{'':28}"+''.join(f"{s:>9}" for s in tot))
for k in K: print(f"{k[0]+' / '+k[1]:28}"+''.join(f"{tot[s][k]/max(1,sec[s]):9.2f}" for s in tot))
