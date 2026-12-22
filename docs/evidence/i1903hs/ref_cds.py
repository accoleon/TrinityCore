"""ref_cds.py: in every stored log, the healer's group cooldowns, personal defensive and potions of the first two fights (a fight ends at 6 s without damage on
the party's enemies). Run with the python of mplus-compare (click); LIB is the folder of i1903gz's lib.py.
seconds from the fight's first damage | creatures dealing or taking damage within 4 s | health lost by the party in the last 5 s, percent of a member summed | lowest member but the tank, tank | members at 70 or less"""
import sys,bisect;sys.path.insert(0,'/tmp/gs')
from lib import *
G={"Healing Tide Totem","Spirit Link Totem","Ascendance","Aura Mastery","Divine Hymn","Power Word: Barrier","Tranquility","Rallying Cry","Revival"}
D={"Astral Shift","Divine Shield","Divine Protection","Desperate Prayer","Barkskin","Fade","Ironbark","Blessing of Sacrifice","Guardian Spirit","Pain Suppression"}
import re
rows=[]
for x,l in sorted(RUNS.items(),key=lambda a:-a[1]):
    r=ref(x);act,ab=r.master();pl=r.players();H=r.by_role('healer');T=(r.by_role('tank') or [None])[0]
    nm=lambda i:ab.get(i) if isinstance(ab.get(i),str) else (ab.get(i) or {}).get('name') or ''
    own={a:v.get("petOwner") for a,v in act.items() if v.get("petOwner")}
    npc=lambda i:act.get(i,{}).get("type")=="NPC" and not own.get(i)
    C=r.events("Casts","Friendlies",check=False);F=r.events("DamageTaken","Friendlies",check=False)
    en=[];hp=[];loss=[]
    for e in F:
        t=r.fs(e['timestamp'])
        if e.get('targetID') not in pl: continue
        if npc(e.get('sourceID')): en.append((t,(e['sourceID'],e.get('sourceInstance') or 0)))
        if e.get('maxHitPoints') and e.get('resourceActor')==2:
            hp.append((t,e['targetID'],100*e['hitPoints']/e['maxHitPoints'])); loss.append((t,100*e.get('amount',0)/e['maxHitPoints']))
    try: hit=[(r.fs(e['timestamp']),(e['targetID'],e.get('targetInstance') or 0)) for e in r.events("DamageTaken","Enemies",check=False) if npc(e.get('targetID'))]
    except Exception: hit=[]
    for e in C:
        if e.get('sourceID') in pl and e.get('maxHitPoints') and e.get('resourceActor')==1: hp.append((r.fs(e['timestamp']),e['sourceID'],100*e['hitPoints']/e['maxHitPoints']))
    hp.sort(key=lambda z:z[0]);en=sorted(en+hit,key=lambda z:z[0]);ts=sorted(z[0] for z in en if z[0]>0)
    f=[[ts[0],ts[0]]]
    for t in ts:
        if t-f[-1][1]>6: f.append([t,t])
        f[-1][1]=t
    f=[q for q in f if q[1]-q[0]>15][:2]
    out=[];seen={}
    for i,(a,b) in enumerate(f):
        most=max(len({z[1] for z in en if u-4<=z[0]<=u+4}) for u in range(int(a),int(b),4))
        out.append(f"  fight {i+1}: {a:.0f}-{b:.0f} s, most creatures at once {most}")
        for e in C:
            t=r.fs(e['timestamp'])
            if e['type']!='cast' or not a-10<=t<=b or e.get('sourceID') not in pl: continue
            n=nm(e['abilityGameID']); healer=e['sourceID'] in H
            pot=healer and re.search(r"Potion|Luster|Light's Potential|Recklessness",n)
            if not (healer and (n in G or n in D) or n=="Rallying Cry" or pot): continue
            if t-seen.get(n,-99)<10: seen[n]=t; continue        # a channel's ticks
            seen[n]=t;h={}
            for u,m,v in hp:
                if u<=t+.05: h[m]=v
                else: break
            o=[v for m,v in h.items() if m!=T] or [100]
            k=len({z[1] for z in en if t-4<=z[0]<=t+4}); lost=sum(v for u,v in loss if t-5<=u<=t)
            out.append(f"    {t-a:6.1f} {n[:30]:30} creatures {k:2} | lost {lost:4.0f} | lowest {min(o):3.0f} tank {h.get(T,100):3.0f} | <=70: {sum(v<=70 for v in h.values())}")
            rows.append((l,n,t-a,k,lost,min(o),h.get(T,100),sum(v<=70 for v in h.values())))
    print(f"== {x} +{l}",[pl[i]['spec'] for i in H]);print("\n".join(out))
import statistics as st
print("\nmedians over all logs, by kind: n | seconds | creatures | lost 5 s | lowest | quartiles of lowest and lost")
for lab,S in (("group cooldowns",G-{"Rallying Cry"}),("Rallying Cry",{"Rallying Cry"}),("personal",D),("potions",None)):
    for lv,LO in (("all",0),("+18 up",18)):
        z=[q for q in rows if q[0]>=LO and (q[1] in S if S else q[1] not in G|D)]
        if len(z)>1: print(lab,lv,len(z),*[round(st.median(q[i] for q in z)) for i in(2,3,4,5)],[round(v) for v in st.quantiles([q[5] for q in z],n=4)],[round(v) for v in st.quantiles([q[4] for q in z],n=4)])
