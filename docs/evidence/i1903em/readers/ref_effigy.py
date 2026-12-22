"""Starvation Effigies 245567 in the stored reference runs: summon, health, lifetime, who killed them, casts, stacks carried."""
from lib import *
import math,sys,statistics as st
def md(v): return round(st.median(v),1) if v else None
def dist(a,b): return math.hypot(a[0]-b[0],a[1]-b[1])
allrows=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv<int(sys.argv[1] if len(sys.argv)>1 else 18): continue
    r=ref(x); act,ab=r.master(); pl=r.players()
    E={a for a,v in act.items() if v.get('gameID')==245567}; S={a for a,v in act.items() if v.get('gameID')==245855}
    owner={a:v.get('petOwner') for a,v in act.items() if v.get('petOwner')}
    tank=[p for p,i in pl.items() if i['role']=='tank'][0]
    de=r.events("DamageTaken","Enemies",check=False); ca=r.events("Casts","Enemies",check=False); deathsE=r.events("Deaths","Enemies",check=False)
    df=r.events("DamageTaken","Friendlies",check=False); buf=r.events("Debuffs","Friendlies",check=False); cf=r.events("Casts","Friendlies",check=False)
    pos=defaultdict(list)
    for ev in (df,cf,de,ca):
        for e in ev:
            if 'x' in e:
                if e.get('resourceActor')==1: k=(e['sourceID'],e.get('sourceInstance') or 1)
                else: k=(e.get('targetID'),e.get('targetInstance') or 1)
                pos[k].append((e['timestamp'],e['x']/100,e['y']/100))
    for v in pos.values(): v.sort()
    def at(k,t):
        v=pos.get(k); 
        if not v: return None
        q=min(v,key=lambda z:abs(z[0]-t)); return q[1:] if abs(q[0]-t)<4000 else None
    summ=[e for e in ca if e.get('sourceID') in S and e.get('abilityGameID')==1238760]
    print('==',x,'+%d'%lv,'Spirit casts',Counter(e['type'] for e in summ))
    U=sorted({(e['targetInstance'] if e.get('targetInstance') else 1) for e in de if e.get('targetID') in E}|{(e.get('sourceInstance') or 1) for e in ca if e.get('sourceID') in E})
    fin=[e['timestamp'] for e in summ if e['type']=='cast']
    for u in U:
        dm=[e for e in de if e.get('targetID') in E and (e.get('targetInstance') or 1)==u]
        cs=[e for e in ca if e.get('sourceID') in E and (e.get('sourceInstance') or 1)==u]
        t1=min([e['timestamp'] for e in dm+cs]); sp=[t for t in fin if t<=t1+300]; ts=max(sp) if sp else t1
        dd=[e['timestamp'] for e in deathsE if e.get('targetID') in E and (e.get('targetInstance') or 1)==u]
        te=dd[0] if dd else None
        by=Counter(); spells=Counter(); hits=Counter()
        for e in dm:
            s=owner.get(e.get('sourceID'),e.get('sourceID')); a=e.get('amount',0)+e.get('absorbed',0); by[pl[s]['spec'].split('-')[-1] if s in pl else str(s)]+=a; spells[ab.get(e.get('abilityGameID'))]+=a
        tot=sum(by.values()) or 1; mh=max([e.get('maxHitPoints',0) for e in dm] or [0])
        ep=next(((e['x']/100,e['y']/100) for e in dm if 'x' in e and e.get('resourceActor')!=1),None) or at((next(iter(E)),u),t1)
        tp=at((tank,1),ts); d0=round(dist(ep,tp),1) if ep and tp else None
        tpe=at((tank,1),te or t1); d1=round(dist(ep,tpe),1) if ep and tpe else None
        b=sum(e['type']=='begincast' for e in cs); c=sum(e['type']=='cast' for e in cs)
        row=dict(run=x,lv=lv,u=u,ts=round(r.fs(ts),1),life=round((te-ts)/1000,1) if te else None,first=round((min([e['timestamp'] for e in dm])-ts)/1000,1) if dm else None,mh=mh,d0=d0,d1=d1,b=b,c=c)
        allrows.append(row)
        print({k:v for k,v in row.items() if k not in('run','lv')},'dmg',round(tot/1e6,1),[(k,round(v/tot,2)) for k,v in by.most_common(5)],[(k,round(v/tot,2)) for k,v in spells.most_common(5)])
    st_=Counter()
    for e in buf:
        if e.get('abilityGameID')==1238801 and e['type'] in('applydebuff','applydebuffstack'): st_[e.get('stack',1)]+=1
    print('   stacks applied',dict(st_))
g=defaultdict(list)
for q in allrows: g['all'].append(q); g[q['lv']].append(q)
for k,v in g.items(): print(k,'n',len(v),'killed',sum(q['life'] is not None for q in v),'life med',md([q['life'] for q in v if q['life'] is not None]),'p90',sorted([q['life'] or 999 for q in v])[int(len(v)*.9)],'first dmg',md([q['first'] for q in v if q['first'] is not None]),'casts fin/unit',round(sum(q['c'] for q in v)/len(v),2),'d0',md([q['d0'] for q in v if q['d0'] is not None]),'d at death',md([q['d1'] for q in v if q['d1'] is not None]),'mh',sorted({q['mh'] for q in v})[-1])
