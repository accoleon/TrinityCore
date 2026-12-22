"""The references' player casts, damage with its tick and swing flags, auras, deaths and haste. ref_all.py OUT.pkl [LOWEST_LEVEL]"""
import pickle,sys
from lib import *
out={}
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv<int(sys.argv[2]) if len(sys.argv)>2 else lv<20: continue
    r=ref(x); act,ab=r.master(); pl=r.players(); owner={a:v.get('petOwner') for a,v in act.items() if v.get('petOwner')}
    D=[]
    for e in r.events("DamageTaken","Enemies",check=False):
        s=owner.get(e.get('sourceID'),e.get('sourceID'))
        if s not in pl or 'targetID' not in e: continue
        D.append((round(r.fs(e['timestamp']),3),s,e.get('abilityGameID'),(e['targetID'],e.get('targetInstance') or 1),e.get('amount',0)+e.get('absorbed',0),bool(e.get('tick')),e.get('hitType'),e.get('sourceID')!=s))
    Cc=[]
    for e in r.events("Casts","Friendlies",check=False):
        if e.get('sourceID') in pl and e['type'] in('cast','begincast'):
            Cc.append((round(r.fs(e['timestamp']),3),e['sourceID'],e['type'],e['abilityGameID'],ab.get(e['abilityGameID']),(e.get('targetID'),e.get('targetInstance') or 1) if e.get('targetID',-1) in act and e['targetID'] not in pl else None,e.get('x',0)/100,e.get('y',0)/100,e.get('classResources')))
    B=[]
    for typ in("Buffs","Debuffs"):
        for side in(("Friendlies",) if typ=="Buffs" else ("Enemies",)):
            try:
                for e in r.events(typ,side,check=False): B.append((round(r.fs(e['timestamp']),3),typ,e['type'],e.get('abilityGameID'),e.get('sourceID'),e.get('targetID'),e.get('stack')))
            except Exception as ex: print(x,typ,side,'none:',str(ex)[:90])
    Dd=[]
    try:
        Dd=[(round(r.fs(e['timestamp']),3),e.get('targetID')) for e in r.events("Deaths","Friendlies",check=False) if e.get('targetID') in pl]
    except Exception as ex: print('deaths',str(ex)[:90])
    out[x]=dict(level=lv,players=pl,names=ab,damage=D,casts=Cc,auras=B,deaths=Dd)
    print(x,lv,len(D),len(Cc),len(B),len(Dd),{i['spec'] for i in pl.values()})
pickle.dump(out,open(sys.argv[1],'wb'),protocol=5)
