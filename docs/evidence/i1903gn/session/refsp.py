import sys; sys.path.insert(0,'.')
from lib import *
import statistics as st
def go(x,lv,full):
    r=ref(x); act,ab=r.master(); pl=r.players()
    S={a for a,v in act.items() if v.get('gameID')==245855}; E={a for a,v in act.items() if v.get('gameID')==245567}
    nm={a:v.get('gameID') for a,v in act.items()}
    owner={a:v.get('petOwner') for a,v in act.items() if v.get('petOwner')}
    de=r.events("DamageTaken","Enemies",check=False); cf=r.events("Casts","Friendlies",check=False); dth=r.events("Deaths","Enemies",check=False)
    inst=lambda e:(e['targetID'],e.get('targetInstance') or 1)
    sp={}
    for e in de:
        if e.get('targetID') in S:
            k=inst(e); q=sp.setdefault(k,[e['timestamp'],e['timestamp'],0,0]); q[0]=min(q[0],e['timestamp']); q[1]=max(q[1],e['timestamp']); q[2]=max(q[2],e.get('maxHitPoints',0)); q[3]+=e.get('amount',0)
    dead={inst(e):e['timestamp'] for e in dth if 'targetID' in e}
    wins=[(q[0],dead.get(k,q[1]),k,q) for k,q in sp.items() if r.fs(q[0])<230]
    wins.sort(); print('==',x,'+%d'%lv)
    for a,b,k,q in wins: print('  Spirit',k[1],'first hit',round(r.fs(a),1),'dead',round(r.fs(b),1),'lives',round((b-a)/1000,1),'health',round(q[2]/1e6,1),'M')
    # union of windows
    W=[]
    for a,b,*_ in wins:
        if W and a<=W[-1][1]: W[-1][1]=max(W[-1][1],b)
        else: W.append([a,b])
    inw=lambda t:any(a<=t<=b for a,b in W); sec=sum(b-a for a,b in W)/1000
    tot=defaultdict(Counter); abil=defaultdict(lambda:defaultdict(Counter)); alive=defaultdict(set)
    for e in de:
        if not inw(e['timestamp']) or 'targetID' not in e: continue
        s=owner.get(e.get('sourceID'),e.get('sourceID'))
        if s not in pl: continue
        c='Spirit' if e['targetID'] in S else 'Effigy' if e['targetID'] in E else 'rest'
        am=e.get('amount',0)+e.get('absorbed',0); s=pl[s]['spec'].split('-')[-1]
        tot[s][c]+=am; abil[s][c][ab.get(e.get('abilityGameID'))]+=am; alive[int(e['timestamp']/1000)].add(inst(e))
    print('  seconds with a Spirit alive',round(sec),' enemies hit a second',round(st.mean(len(v) for v in alive.values()),1))
    P=Counter()
    for s,c in tot.items(): P.update(c)
    for s,c in list(tot.items())+[('PARTY',P)]:
        z=sum(c.values()); print('  %-12s %5.0fk/s'%(s,z/sec/1e3),{k:'%.0f%%'%(100*c[k]/z) for k in('Spirit','Effigy','rest')})
    if not full: return
    casts=defaultdict(Counter); prim=defaultdict(lambda:defaultdict(Counter))
    for e in cf:
        if e['type']!='cast' or not inw(e['timestamp']) or e.get('sourceID') not in pl: continue
        s=pl[e['sourceID']]['spec'].split('-')[-1]; n=ab.get(e.get('abilityGameID')); casts[s][n]+=1
        t=e.get('targetID'); 
        if t in act and t not in pl: prim[s][n]['Spirit' if t in S else 'Effigy' if t in E else 'rest']+=1
    for s in casts:
        if s in('Restoration',): continue
        print('  --',s,'casts/min:',', '.join('%s %.1f'%(n,v*60/sec) for n,v in casts[s].most_common(16)))
        print('     cast targets:',{n:dict(v) for n,v in sorted(prim[s].items(),key=lambda z:-sum(z[1].values()))[:9]})
        for c in('Spirit','rest'):
            z=sum(abil[s][c].values()) or 1; print('     damage on',c,', '.join('%s %.0f%%'%(n,100*v/z) for n,v in abil[s][c].most_common(9)))
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv>=20: go(x,lv,lv==24)
