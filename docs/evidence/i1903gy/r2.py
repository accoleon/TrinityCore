"""reference: tank health, damage taken by kind and by member, healing on the tank, 4 s bins from first hit. r2.py RUN"""
import sys; sys.path.insert(0,'/tmp/gm'); sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import importlib.util as u,glob,os
s=u.spec_from_file_location('reflib','/tmp/gm/reflib.py'); m=u.module_from_spec(s); s.loader.exec_module(m)
import collections as C,math,pickle
out={}
for x in sys.argv[1:]:
    r=m.ref(x); act,ab=r.master(); pl=r.players(); tk=[p for p,i in pl.items() if i['role']=='tank'][0]
    df=r.events("DamageTaken","Friendlies",check=False); h=r.events("Healing","Friendlies",check=False); de=r.events("DamageTaken","Enemies",check=False)
    t0=[e['timestamp'] for e in de if (act.get(e.get('sourceID'),{}).get('petOwner') or e.get('sourceID')) in pl][0]
    out[x]=dict(t0=t0/1000,tk=tk,pl=pl,ab=ab,act={a:v.get('name') for a,v in act.items()},taken=[((e['timestamp']-t0)/1000,e) for e in df if -5e3<e['timestamp']-t0<4e5],heal=[((e['timestamp']-t0)/1000,e) for e in h if -5e3<e['timestamp']-t0<4e5],dealt0=t0)
    out[x]['fs0']=r.fs(t0)
pickle.dump(out,open('ref_taken.pkl','wb'))
