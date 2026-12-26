"""logplan.py LOG...: from the first pull to The Hoardmonger, every offering a logged party gathered: second, member, spawn (by the member's nearest known place), the health the
creatures struck in the last 5 s had left (share of their largest seen), whether the party fought, the tank's distance, how the member came and went (its movement spells), and per log the sixth offering
against the end of the fight before it, the placings and who placed them. A pool leaves no cast: a member within 16 yd of one with 6 s without a cast."""
from track import *
from collections import defaultdict
MOVE={'Sprint','Heroic Leap','Ghost Wolf','Spirit Walk','Divine Steed','Shadowstep','Charge','Blink','Shimmer','Fel Rush','Vengeful Retreat','Stealth','Travel Form','Roll','Disengage','Aspect of the Cheetah','Wraith Walk',"Death's Advance",'Dash','Stampeding Roar','Gust of Wind','Vanish','Sap','Burning Rush','Glide'}
early=[]
for rid in sys.argv[1:]:
    try: r=ref(rid); act,sp=r.master(); pl=r.players(); tr=m.cor.tracks(r)
    except Exception as e: print(rid,'ERR',str(e)[:80]); continue
    dd=list(r.events('DamageDone','Friendlies',check=False)); hits=[]; hp=defaultdict(list); boss=0
    for e in dd:
        a=act.get(e.get('targetID'),{}); t=r.fs(e['timestamp'])
        if a.get('name')=='The Hoardmonger': boss=min(boss or t,t)
        if e.get('sourceID') in pl: hits.append(t)
        if e.get('maxHitPoints') and e.get('targetID') not in pl: hp[(e['targetID'],e.get('targetInstance',0))].append((t,e.get('hitPoints',0),e['maxHitPoints']))
    hits=sorted(t for t in hits if t<boss)
    fights=[]
    for t in hits:
        if fights and t-fights[-1][1]<=5: fights[-1][1]=t
        else: fights.append([t,t])
    fights=[f for f in fights if f[1]-f[0]>=8]
    cs=defaultdict(list)
    for e in r.events('Casts','Friendlies',check=False):
        w=e.get('sourceID')
        if w in pl and e.get('abilityGameID')!=1: cs[w].append((r.fs(e['timestamp']),e['abilityGameID'],e['type'],sp.get(e['abilityGameID']) or ''))
    def at(p,t):
        s=tr.get(p,[]); return min(s,key=lambda q:abs(q[0]-t),default=None)
    tank=next((p for p in pl if pl[p]['spec'].split('-')[-1] in('Blood','Protection','Guardian','Brewmaster','Vengeance')),None)
    got=[]; placed=[]
    for p,ev in cs.items():
        ev.sort()
        for i,(t,a,k,n) in enumerate(ev):
            if t>boss: break
            if a in(1239001,1239300) and k=='begincast' and not any(t<u<t+2.7 and kk=='begincast' for u,_,kk,_ in ev): got.append((t+3,t,p,'berry' if a==1239001 else 'barrel'))
            if a==1239490 and k=='cast': placed.append((t,p))
    pools={}
    for pool in('salmon458','salmon498'):
        x,y=O[pool]
        for p in pl:
            if p==tank: continue
            c=[t for t,_,_,_ in cs[p]]
            for q in tr.get(p,[]):
                if 20<q[0]<boss and math.hypot(q[1]-x,q[2]-y)<16:
                    a=max((t for t in c if t<=q[0]),default=0); b=min((t for t in c if t>q[0]),default=boss)
                    if b-a>=6 and (pool not in pools or b-a>pools[pool][1]-pools[pool][0]): pools[pool]=(a,b,p)
    need=6-len(got)
    for pool,(a,b,p) in sorted(pools.items(),key=lambda z:z[1][0])[:max(0,need)]: got.append((b,a,p,pool))
    print(f"== {rid} boss {boss:.0f}; fights "+' '.join(f"{a:.0f}-{b:.0f}" for a,b in fights)+f"; pools not seen {max(0,6-len(got))}")
    for end,t,p,what in sorted(got):
        inf=next((f for f in fights if f[0]<=t<=f[1]),None); left=0; full=0
        for u,v in hp.items():
            z=[x for x in v if t-5<=x[0]<=t+1]
            if z: left+=z[-1][1]; full+=z[-1][2]
        me,tk=at(p,t),at(tank,t) if tank else None
        site=min(((k,math.hypot(me[1]-x,me[2]-y)) for k,(x,y) in O.items()),key=lambda z:z[1]) if me and abs(me[0]-t)<12 and what in('berry','barrel') else (what,0)
        mv=lambda a,b:','.join(sorted({n for u,_,k,n in cs[p] if a<=u<=b and n in MOVE})) or 'on foot'
        print(f"  {end:5.0f} s {pl[p]['spec'].split('-')[-1]:12} {site[0]:9} "+(f"in the fight, {100*left/full:.0f}% of the struck left, its end in {inf[1]-t:.0f} s" if inf and full else 'party in a fight' if inf else 'between fights')+(f", tank {math.hypot(me[1]-tk[1],me[2]-tk[2]):.0f} yd" if me and tk else '')+f", there: {mv(t-15,t)}, back: {mv(end,end+12)}")
    ends=sorted(x[0] for x in got); last=[f[1] for f in fights if f[1]<=boss-15]
    if len(ends)>=6: early.append((ends[5]-max(last,default=0),boss-ends[5]))
    who=defaultdict(int)
    for _,p in placed: who[pl[p]['spec'].split('-')[-1]]+=1
    print('  placed '+(f"{min(placed)[0]:.0f}-{sorted(placed)[:6][-1][0]:.0f} s by "+', '.join(f"{a} {b}" for a,b in who.items()) if placed else '-'))
import statistics as S
if early: print(f"sixth in hand: {S.median(b for _,b in early):.0f} s before the boss in the median of {len(early)} logs ({min(b for _,b in early):.0f} to {max(b for _,b in early):.0f})")
