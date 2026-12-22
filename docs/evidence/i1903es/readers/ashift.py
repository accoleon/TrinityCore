"""Every Astral Shift of our healers: why it was cast, health then, what it met in 12 s. Writes hd.pkl: per healer run, hits, casts, stands."""
import sqlite3,json,collections,pickle,bisect
from model import NAME
out=[]
for s in ['dd','df','dg','dn']:
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
    for P in pickle.load(open(f'd_{s}.pkl','rb')):
        h=P['mem']['healer']; g=','.join(str(v) for v in P['mem'].values())
        H=[(t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id={P['run']} and guid={h} and map=2825 and t>={P['t0']} and subsystem='Combat' and feature='damage' and type='taken' order by t,id")]
        A=[(t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id={P['run']} and guid={h} and map=2825 and t>={P['t0']} and subsystem='Combat' and feature='cooldown' and type='cast' and json_extract(payload,'$.spell')=108271 order by t")]
        St=[(t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id={P['run']} and guid in ({g}) and map=2825 and t>={P['t0']} and subsystem='Group' and feature='pull' and type='chain' order by t")]
        He=[(t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id={P['run']} and guid in ({g}) and map=2825 and t>={P['t0']} and subsystem='Combat' and feature='heal' and type='done' and payload like '%\"target\":\"Kukokarn%' order by t,id")]
        out.append(dict(set=s,run=P['run'],suf=P['suf'],t0=P['t0'],hits=[x for x in H if x[1]['damage']+x[1]['absorbed']>0],as_=A,chain=St,heals=He,deaths=[t for t,ro,ty,q in P['deaths'] if ro=='healer' and ty=='died'],revs=[t for t,ro,ty,q in P['deaths'] if ro=='healer' and ty=='revived'],enc=P['enc'],end=max(P['fight'] or [0])))
pickle.dump(out,open('hd.pkl','wb'))
