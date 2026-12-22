"""References +21..+25 up to The Hoardmonger: every swing of a trash creature on a member that is not the tank, the way each creature was met (who hit it first, when the tank did), and the Spirits' deaths in their fights."""
from reflib import *
import math,statistics as st,pickle,bisect
D=lambda a,b: math.hypot(a[0]-b[0],a[1]-b[1])
allp={}
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if not 21<=lv<=25: continue
    r=ref(x); act,ab=r.master(); pl=r.players(); own={a:v.get('petOwner') for a,v in act.items() if v.get('petOwner')}
    tank=[p for p,i in pl.items() if i['role']=='tank'][0]
    de=r.events("DamageTaken","Enemies",check=False); df=r.events("DamageTaken","Friendlies",check=False); ca=r.events("Casts","Enemies",check=False); cf=r.events("Casts","Friendlies",check=False); dE=r.events("Deaths","Enemies",check=False); dF=r.events("Deaths","Friendlies",check=False)
    ent={a:v.get('gameID') for a,v in act.items()}; nm={a:v.get('name') for a,v in act.items()}
    H=[a for a,v in act.items() if 'Hoardmonger' in (v.get('name') or '')]
    hb=min([e['timestamp'] for e in de if e.get('targetID') in H] or [1e18])
    pos=defaultdict(list)
    for ev in (df,cf,de,ca):
        for e in ev:
            if 'x' in e:
                k=(e['sourceID'],e.get('sourceInstance') or 1) if e.get('resourceActor')==1 else (e.get('targetID'),e.get('targetInstance') or 1)
                pos[k].append((e['timestamp'],e['x']/100,e['y']/100))
    for v in pos.values(): v.sort()
    def at(k,t,tol=4000):
        v=pos.get(k)
        if not v: return None
        i=bisect.bisect_left(v,(t,)); c=[v[j] for j in(i-1,i) if 0<=j<len(v)]; q=min(c,key=lambda z:abs(z[0]-t)); return q[1:] if abs(q[0]-t)<tol else None
    M={}
    for e in de:
        if e['timestamp']>=hb or e.get('targetID') in pl: continue
        s=own.get(e.get('sourceID'),e.get('sourceID'))
        if s not in pl: continue
        k=(e['targetID'],e.get('targetInstance') or 1); m=M.setdefault(k,dict(ent=ent.get(k[0]),name=nm.get(k[0]),first={},swing=[],kill=None,t=[e['timestamp'],0]))
        m['first'].setdefault(s,(e['timestamp'],ab.get(e.get('abilityGameID')))); m['t'][1]=e['timestamp']
    for e in dE:
        k=(e.get('targetID'),e.get('targetInstance') or 1)
        if k in M: M[k]['kill']=e['timestamp']
    for e in df:
        if e['timestamp']>=hb or e.get('abilityGameID')!=1 or e.get('targetID') not in pl: continue
        k=(e.get('sourceID'),e.get('sourceInstance') or 1)
        if k not in M: M[k]=dict(ent=ent.get(k[0]),name=nm.get(k[0]),first={},swing=[],kill=None,t=[e['timestamp'],0])
        M[k]['swing'].append((e['timestamp'],e['targetID'],e.get('amount',0),(e.get('amount',0)+e.get('absorbed',0))))
        M[k]['t'][0]=min(M[k]['t'][0],e['timestamp'])
    n=len(M); non=[]
    for k,m in M.items():
        for t,v,a,full in m['swing']:
            if v!=tank:
                tp=at((tank,1),t); vp=at((v,1),t); ft=m['first'].get(tank)
                non.append((k,m['name'],t,v,a,D(tp,vp) if tp and vp else None,'after' if ft and ft[0]<=t else 'before'))
    allsw=sum(len(m['swing']) for m in M.values())
    role={p:i['spec'].split('-')[-1]+'/'+i['role'] for p,i in pl.items()}
    lat=[]; who=Counter()
    for k,m in M.items():
        if not m['first'] or m['ent']==245567: continue
        f=min(m['first'].items(),key=lambda z:z[1][0]); who[role[f[0]]]+=1
        if tank in m['first']: lat.append((m['first'][tank][0]-f[1][0])/1000)
    print(f"== {x} +{lv} creatures {n} swings {allsw} on others {len(non)} ({len(non)/max(allsw,1):.0%}) deaths before Hoardmonger {[(round(r.fs(e['timestamp'])),role.get(e['targetID'])) for e in dF if e['timestamp']<hb and e.get('targetID') in pl]}")
    print('   first hit by',dict(who),'| tank later by s: median',round(st.median(lat),1),'p90',round(sorted(lat)[int(.9*len(lat))],1),'never hit by tank',sum(1 for m in M.values() if m['first'] and tank not in m['first'] and m['ent']!=245567))
    d=[z[5] for z in non if z[5] is not None]
    if d: print('   tank distance at a swing on another: median',round(st.median(d)),'p90',round(sorted(d)[int(.9*len(d))]),'| before the tank hit it',sum(z[6]=='before' for z in non),'| by creature',Counter(z[1] for z in non).most_common(5),'| on',Counter(role[z[3]] for z in non).most_common(5))
    for k,m in sorted(M.items(),key=lambda z:z[1]['t'][0]):
        if m['ent']==245855:
            e=m['kill'] or m['t'][1]; s=m['t'][0]
            rest=[q for q in M.values() if q['ent']!=245567 and q is not m and q['t'][0]<=e]
            left=[q for q in rest if (q['kill'] or q['t'][1])>e]; dead=[q for q in rest if q['t'][1]>=s and (q['kill'] or q['t'][1])<=e]
            print('   Spirit',round(r.fs(s)),'life',round((e-s)/1000),'killed' if m['kill'] else 'open','| others dead before',len(dead),'still alive',len(left),Counter(q['name'] for q in left).most_common(4))
    allp[x]=dict(M=M,non=non,role=role,tank=tank)
pickle.dump(allp,open('ref_a.pkl','wb'))
