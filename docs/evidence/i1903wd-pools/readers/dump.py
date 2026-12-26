"""dump.py LOG...: one pickle per stored log up to 5 s past The Hoardmonger's death: positions, casts, damage both ways, heals, buffs"""
import os,sys,pickle
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode=True
from track import *
for rid in sys.argv[1:]:
    try:
        r=ref(rid); act,ab=r.master(); pl=r.players()
        ev={k:list(r.events(k,h,check=False)) for k,h in(('DamageDone','Friendlies'),('DamageTaken','Friendlies'),('Casts','Friendlies'),('Healing','Friendlies'),('Buffs','Friendlies'),('Deaths','Friendlies'))}
        try: ev['EnemyCasts']=list(r.events('Casts','Enemies',check=False))
        except BaseException as e: ev['EnemyCasts']=[]
        name=lambda a: act.get(a,{}).get('name')
        bt=[r.fs(e['timestamp']) for e in ev['DamageDone'] if name(e.get('targetID'))=='The Hoardmonger']
        end=max(bt)+5
        out=dict(rid=rid,actors={a:(v.get('name'),v.get('petOwner'),v.get('type')) for a,v in act.items()},ab=ab,players=pl,pos=r.positions(),boss=(min(bt),max(bt)))
        for k,v in ev.items(): out[k]=[dict(e,t=r.fs(e['timestamp'])) for e in v if r.fs(e['timestamp'])<end]
        pickle.dump(out,open(f'logs/{rid}.pkl','wb')); print(rid,out['boss'],{k:len(out[k]) for k in ev},len(out['pos']))
    except BaseException as e: print(rid,'ERR',repr(e)[:150])
