"""The logged Protection Paladin's shares for bot_gather_tank: its incoming, health lost and own healing over the rows of the creatures alive, first two gathers."""
import collections
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
x=ref('27677950'); t=x.by_role('tank')[0]; f=lambda e:x.fs(e['timestamp'])
ROW={241813:60081,241816:53334,245855:111666,241814:33852}
A=x.master()[0]; gid=lambda i:(A.get(i) or {}).get('gameID')
def ev(d,h='Friendlies'): return x.events(d,h,10,150,check=False)
D=ev('DamageDone'); T=[e for e in ev('DamageTaken') if e.get('targetID')==t]; H=[e for e in ev('Healing') if e.get('targetID')==t]
life={}
for e in D:
    k=(e['targetID'],e.get('targetInstance',0))
    if gid(e['targetID']) in ROW: a,b=life.get(k,(f(e),f(e))); life[k]=(min(a,f(e)),max(b,f(e)))
for e in T:
    k=(e.get('sourceID'),e.get('sourceInstance',0))
    if gid(e.get('sourceID')) in ROW: a,b=life.get(k,(f(e),f(e))); life[k]=(min(a,f(e)),max(b,f(e)))
v=lambda e:(e.get('amount') or 0)
for lo,hi in ((15,80),(30,80),(80,150),(15,150)):
    rows=sum(ROW[gid(k[0])]*max(0,min(b,hi)-max(a,lo)) for k,(a,b) in life.items())
    w=lambda E:[e for e in E if lo<=f(e)<hi]
    inc=sum(v(e)+(e.get('absorbed') or 0) for e in w(T) if gid(e.get('sourceID')) in ROW); lost=sum(v(e) for e in w(T)); dealt=sum(v(e)+(e.get('absorbed') or 0) for e in w(D))
    own=[e for e in w(H) if e.get('sourceID')==t and e['type']=='heal']; g=lambda ids:sum(v(e)+(e.get('overheal') or 0) for e in own if (e['abilityGameID'] in ids))
    dmg={1245923,143924}; tot=sum(v(e)+(e.get('overheal') or 0) for e in own)
    S=hi-lo; print(lo,hi,'creatures',sum(1 for a,b in life.values() if a<hi and b>lo),'rows k/s',round(rows/S/1e3),'raw',round(inc/rows,3),'reach',round(lost/rows,3),'heal of damage (Solace, Leech)',round(g(dmg)/dealt,4),'other own heal over rows',round((tot-g(dmg))/rows,3),'dealt',round(dealt/S/1e3))
for k,(a,b) in sorted(life.items(),key=lambda z:z[1]): print(gid(k[0]),k,round(a,1),round(b,1))
