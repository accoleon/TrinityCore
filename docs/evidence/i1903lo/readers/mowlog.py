"""the log's buff lists: Bladestorms begun without Master of Warfare's upgrade 1269391, and those in which it appears before the last strike"""
exec(open('ref20.py').read().split("A=float")[0])
n=u=0; det=[]
for a,b in((0,205),(208,395),(505,730),(740,930),(910,1145),(1301,1398)):
    dm=sorted((r.fs(e['timestamp']),e['abilityGameID'],e.get('buffs') or '') for e in r.events('DamageDone','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='damage')
    st=[r.fs(e['timestamp']) for e in r.events('Casts','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='cast' and e['abilityGameID']==446035]
    for t in st:
        x=[(q,'.1269391.' in '.'+z) for q,s,z in dm if t<=q<t+4.6 and z]
        if len(x)<5 or x[0][1]: continue
        n+=1; f=next((q for q,h in x if h),None); u+=f is not None; det.append(f and round(f-t,2))
print('log: Bladestorms begun without the upgrade',n,'upgraded inside',u,det)
