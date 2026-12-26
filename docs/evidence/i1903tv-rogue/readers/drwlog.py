"""drwlog.py: every Dancing Rune Weapon cast of the two logged Blood tanks, seconds of the key and from the ridge's stand."""
from ourrogue import *
for run in('22980036','26968381'):
    r=ref(run);S=load(run);t0=next((t for t,n in anchors(S) if n=='Ridge'))
    c=[r.fs(e['timestamp']) for e in r.events('Casts','Friendlies',-5,2100,check=False) if e.get('sourceID')==S['tank'] and e['type']=='cast' and e['abilityGameID']==49028]
    v=C.Counter(int((d[0]-t0)//5)*5 for d in S['dmg'] if d[1]==S['tank'] and d[4]==433895 and d[5]>0 and -30<=d[0]-t0<45)
    print(run,'stand',round(t0),'casts',[(round(x),round(x-t0)) for x in c],'Vampiric Strike hits per 5 s from the stand',sorted(v.items()))
