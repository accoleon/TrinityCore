from split import *
import sqlite3
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r; R=refside("24460440"); N=R['names']; m=next(g for g,s in R['members'].items() if s=="Monk-Brewmaster"); a=stack0(R['hits'])
BR=('Purifying Brew','Celestial Infusion','Fortifying Brew','Black Ox Brew','Expel Harm','Healing Potion','Touch of Death','Dampen Harm','Lay on Hands','Blessing of Sacrifice','Refreshing Drink','Healthstone','Invigorating Healing Potion','Silvermoon Health Potion','Blessing of Protection','Divine Protection','Aura Mastery','Zen Meditation')
def line(lab,a,D,C,HP,hits,end):
    print('\n'+lab)
    for t0 in range(-8,end,6):
        w=lambda t:a+t0<=t<a+t0+6
        d=[x for x in D if w(x[0])]; en=len({h[5] for h in hits if w(h[0])}); at=len({x[4] for x in d if x[1]=='Melee'})
        h=[x[1] for x in HP if w(x[0])]
        print(f"{t0:4} enemies struck {en:3} attackers {at:3} melee swings {sum(x[1]=='Melee' for x in d):3} lost/s: melee {sum(x[2] for x in d if x[1]=='Melee')/6e3:5.0f} stagger {sum(x[2] for x in d if x[1]=='Stagger')/6e3:5.0f} other {sum(x[2] for x in d if x[1] not in('Melee','Stagger'))/6e3:5.0f} | health min {min(h) if h else -1:4.0f} max {max(h) if h else -1:4.0f} | {[f'{c[0]-a:.0f} '+c[1] for c in C if w(c[0])]}")
D=[];HP=[]
for e in r.events("DamageTaken","Friendlies",a-10,a+90):
    if e.get('targetID')==m and e['type']=='damage':
        t=r.fs(e['timestamp']); D.append((t,nm(e['abilityGameID'],N),e.get('amount',0),0,(e.get('sourceID'),e.get('sourceInstance'))))
        if e.get('maxHitPoints'): HP.append((t,100*e['hitPoints']/e['maxHitPoints']))
C=[(c[0],nm(c[2],N)) for c in R['casts'] if c[1]==m and nm(c[2],N) in BR]
line('log',a,D,C,HP,R['hits'],80)
b="/tmp/nn/w/nn"; O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
for o in O:
    if "Monk-Brewmaster" not in o['members'].values(): continue
    m=next(g for g,s in o['members'].items() if s=="Monk-Brewmaster"); a=stack0(o['hits']); s0=o['start']
    q=db.execute("select t,spell,health_removed,hp,max_hp,source from damage_taken where guid=? and t between ? and ? order by t",(m,s0+a*1000-10000,s0+a*1000+90000)).fetchall()
    D=[((x[0]-s0)/1000,nm(x[1] or 0),x[2] or 0,0,x[5]) for x in q]; HP=[((x[0]-s0)/1000,100*x[3]/x[4]) for x in q if x[4]]
    line('ours '+o['label'],a,D,[(c[0],nm(c[2])) for c in o['casts'] if c[1]==m and nm(c[2]) in BR],HP,o['hits'],80)
