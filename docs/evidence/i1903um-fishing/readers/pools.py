"""pools.py LOG...: offerings a party needs beyond its berry and apple casts (= its salmon pools), and every member seen within 16 yd of a pool: when it
was seen there, its silence (no own cast) around that time, damage taken in it, and the placements that bound the catch (the k-th needs k offerings)."""
from track import *
from collections import defaultdict
def cast_name(sp,a): return sp.get(a) or a
for rid in sys.argv[1:]:
    try: r=ref(rid); act,sp=r.master(); pl=r.players(); tr=m.cor.tracks(r)
    except Exception as e: print(rid,'ERR',str(e)[:90]); continue
    boss=min((r.fs(e['timestamp']) for e in r.events('DamageDone','Friendlies',check=False) if act.get(e.get('targetID'),{}).get('name')=='The Hoardmonger'),default=0)
    own=defaultdict(list); place=[]; beg={}; got=0; gets=[]
    for e in r.events('Casts','Friendlies',check=False):
        t=r.fs(e['timestamp']); w=e.get('sourceID'); a=e.get('abilityGameID')
        if w not in pl or t>boss+30: continue
        if a!=1: own[w].append((t,cast_name(sp,a),e['type']))
        if a==1239490 and e['type']=='cast': place.append(t)
        if a in(1239001,1239300): beg.setdefault(w,[]).append((t,a,e['type']))
    # an apples cast leaves only its begin: it ended when the member began nothing else for 2.9 s
    for w,b in beg.items():
        for t,a,k in b:
            if a==1239001 and k=='cast': gets.append((t,'berries'))
            if a==1239300 and k=='begincast' and not any(t<u<t+2.7 and kk=='begincast' for u,_,kk in own[w]): gets.append((t+3,'apples'))
    dmg=defaultdict(list)
    for e in r.events('DamageTaken','Friendlies',check=False):
        if e.get('targetID') in pl and (e.get('amount') or 0)+(e.get('absorbed') or 0)>0: dmg[e['targetID']].append(r.fs(e['timestamp']))
    print(f"== {rid} boss {boss:.0f} pools {6-len(gets)} counted {' '.join(f'{n[0]}{t:.0f}' for t,n in sorted(gets))} placed {' '.join(f'{t:.1f}' for t in sorted(place)[:7])}")
    for pool in('salmon458','salmon498'):
        x,y=O[pool]
        for p,s in tr.items():
            v=sorted((q[0],math.hypot(q[1]-x,q[2]-y)) for q in s if 20<q[0]<boss)
            near=[q for q in v if q[1]<16]
            if not near: continue
            ts=sorted(own[p]); c=[t for t,_,_ in ts]
            sil=[]
            for i in range(len(c)-1):
                a,b=c[i],c[i+1]
                if b-a>=5 and any(a-2<=t<=b+2 for t,_ in near): sil.append(f"{a:.1f}-{b:.1f} ({b-a:.0f}s, hit {sum(a<t<b for t in dmg[p])}x, {ts[i][1]} / {ts[i+1][1]})")
            print(f"   {pool} {pl[p]['spec'][:14]} seen {' '.join(f'{t:.0f}:{d:.0f}yd' for t,d in near[:12])} | {'; '.join(sil)}")
    # the longest silences between 60 s and the boss, wherever
    L=[]
    for p,ts in own.items():
        c=sorted(t for t,_,_ in ts)
        for a,b in zip(c,c[1:]):
            if b-a>=9 and 45<a<boss: L.append((b-a,f"{pl[p]['spec'][:12]} {a:.0f}-{b:.0f} hit {sum(a<t<b for t in dmg[p])}x"))
    print('   silent 9 s+: '+'; '.join(x for _,x in sorted(L,reverse=True)[:6]))
