"""Frenzied Regeneration a minute by health and charges-independent: time at each health in combat (from the druid's own events)."""
import sqlite3,json,collections as C
M=C.Counter();R=C.Counter();n=C.Counter()
band=lambda h:'95+' if h>=95 else '80-95' if h>=80 else '70-80' if h>=70 else '60-70' if h>=60 else '<60'
for g in('g20','g22','g23','g24','g25a'):
    r=sqlite3.connect(g+'.sqlite')
    P={}
    for t,js in r.execute("select t,js from ev where side in('source:Casts','source:Resources','target:DamageTaken','target:Healing','source:Healing')"):
        j=json.loads(js)
        if j.get('maxHitPoints',0)>1e6 and (j.get('resourceActor')==1 and j['sourceID']==j.get('sourceID') or 1):
            if 'attackPower' in j and j['attackPower']>3000: P[t]=100*j['hitPoints']/j['maxHitPoints']
    inc=[];on=None
    for t,ty in r.execute("select t,type from ev where side='target:Buffs' and ab=102558 order by rowid"):
        if ty=='applybuff': on=t
        elif ty=='removebuff': inc.append((on or 0,t))
    I=lambda t:any(a<=t<=b for a,b in inc)
    k=sorted(P)
    for a,b in zip(k,k[1:]):
        if b-a<3000: M[I(a),band(P[a])]+=(b-a)/60000
    for t,js in r.execute("select t,js from ev where side='source:Casts' and ab=22842 and type='cast'"):
        j=json.loads(js); R[I(t),band(100*j['hitPoints']/j['maxHitPoints'])]+=1
for k in sorted(M,key=str): print('Incarnation' if k[0] else 'outside',k[1],'min %.1f'%M[k],'casts',R[k],'a minute %.1f'%(R[k]/M[k]))
