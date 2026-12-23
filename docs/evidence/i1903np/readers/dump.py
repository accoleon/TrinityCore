"""dump.py ours|logs: the damage of the players on creatures as plain rows, one pickle a key or log in WORK/ours_<key>.pkl, log_<n>.pkl:
dmg [(t, class or spec, role, spell, unit, entry, amount, killed)], pos {unit: [(t, x, y, hp, max)]} of a log. Times in seconds of the key."""
import sys, json, pickle, sqlite3, os
from concurrent.futures import ProcessPoolExecutor
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/w'; DB=W[:-1]+'bots-events.sqlite'; CL={1:'Arms',2:'Holy',4:'Subtlety',6:'Blood',7:'Elemental',10:'Brewmaster',11:'Feral'}
LOGS=['nMqTCFLx9XH31vG6#14','26582959','26019547','26976463','27177711','27217303','27263458','27596246']
def ours(k):
    c=sqlite3.connect(f'file:{DB}?mode=ro',uri=True); bots={g:(n,cl) for g,n,cl in c.execute("select guid,name,class from bot where name like ?",('%'+k,)) if n[-2:]==k and g>94}
    out=[]; q=','.join(map(str,bots)); t0=None
    for t,p in c.execute("select t,payload from event where run_id=3 and subsystem='Group' and type='keystone' and payload like '%\"running\"%' order by id"):
        j=json.loads(p)
        if j['group']==G[k]: t0=t0 or t; inst=j['instance_id']
    for t,g,p in c.execute(f"select t,guid,payload from event where run_id=3 and guid in({q}) and subsystem='Combat' and feature='damage' and type='done' and t>=? order by t",(t0,)):
        j=json.loads(p)
        if j.get('reflected') or not j.get('target_entry') or not str(j.get('target_guid')).startswith('Creature'): continue
        n,cl=bots[g]; out.append(((t-t0)/1e3,CL[cl],'tank' if cl in(6,10) else 'heal' if cl==2 else 'dps',j['spell'],int(j['target_guid'].split('-')[-1],16),j['target_entry'],j['amount'],bool(j['killed'])))
    pickle.dump(dict(key=k,t0=t0,inst=inst,group=G[k],dmg=out),open(f'{W}/ours_{k}.pkl','wb')); return k,len(out),out[-1][0]
def logs(i):
    sys.path.insert(0,__file__.rsplit('/docs/evidence',1)[0]+'/docs/evidence/i1903mw/readers'); import abil
    for rid,r,end in abil.refs([LOGS[i]]):
        pl=r.players(); own=r.owner(); act,_=r.master(); pos=r.positions(); out=[]
        for e in abil.mpc.ref_damage_events(r,0,end):
            o=e.get('sourceID'); o=o if o in pl else own.get(o)
            if e['type']!='damage' or o not in pl or e['targetID'] in pl or e['targetID'] in own: continue
            out.append((r.fs(e['timestamp']),pl[o]['spec'].split('-')[1],{'healer':'heal','tank':'tank'}.get(pl[o]['role'],'dps'),e['abilityGameID'],f"{e['targetID']}.{e.get('targetInstance',0)}",act.get(e['targetID'],{}).get('gameID',0),e.get('amount',0)+e.get('absorbed',0),bool(e.get('overkill'))))
        pickle.dump(dict(key=LOGS[i],dmg=out,pos={k:[(v[0],v[1],v[2],v[4],v[5]) for v in x] for k,x in pos.items()},roles={f'{a}.0':p['role'] for a,p in pl.items()}),open(f'{W}/log_{i}.pkl','wb')); return rid,len(out),end
    return i,'none'
c=sqlite3.connect(f'file:{DB}?mode=ro',uri=True); G={}
for (p,) in c.execute("select payload from event where run_id=3 and type='keystone' and payload like '%\"holder\"%'"):
    j=json.loads(p); G[j['holder'][-2:]]=j['group']
if __name__=='__main__':
    f,a=(ours,sorted(G)) if sys.argv[1]=='ours' else (logs,range(len(LOGS)))
    with ProcessPoolExecutor(5) as ex:
        for x in ex.map(f,a): print(*x,flush=True)
