from split import *
import sqlite3, statistics as st
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r; R=refside("24460440",hi=900); N=R['names']; m=next(g for g,s in R['members'].items() if s=="Monk-Brewmaster")
# the stagger tick (0.5 s) in percent of maximum health just before each purify
def out(lab,ticks,cs,mx):
    v=[]
    for t in cs:
        p=[x for x in ticks if t-.75<=x[0]<=t+.02]; v.append(100*p[-1][1]/mx if p else 0)
    q=sorted(v); print(lab,'n',len(v),'tick %% of max health at Purifying Brew: min %.2f q25 %.2f median %.2f q75 %.2f'%(q[0],q[len(q)//4],q[len(q)//2],q[3*len(q)//4]),[round(x,2) for x in v[:14]])
T=[(r.fs(e['timestamp']),e.get('unmitigatedAmount',0)) for e in r.events("DamageTaken","Friendlies",-7,900) if e.get('targetID')==m and e['type']=='damage' and e['abilityGameID']==124255]
cs=lambda n:[c[0] for c in R['casts'] if c[1]==m and nm(c[2],N)==n]
out('log',T,cs('Purifying Brew'),1288000); print('log Black Ox Brew',len(cs('Black Ox Brew')),'Fortifying',[round(x) for x in cs('Fortifying Brew')],'Celestial Infusion',[round(x) for x in cs('Celestial Infusion')][:14])
for b in("/tmp/nn/w/nfw","/tmp/nn/w/nn"):
    O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
    for o in O:
        if "Monk-Brewmaster" not in o['members'].values(): continue
        m=next(g for g,s in o['members'].items() if s=="Monk-Brewmaster"); s0=o['start']
        T=[((t-s0)/1000,x or 0) for t,x in db.execute("select t,original from damage_taken where guid=? and spell=124255 order by t",(m,))]
        out(b[-3:]+' '+o['label'],T,[c[0] for c in o['casts'] if c[1]==m and nm(c[2])=='Purifying Brew'],1288000)
