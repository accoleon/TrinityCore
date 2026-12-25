"""Shared by deaths.py, faults.py and tankdist.py: the keys of a run with their members, samples and falls."""
import sqlite3,json,math,collections,subprocess,functools
ALIVE=1
def open_db(path): return sqlite3.connect('file:%s?mode=ro'%path,uri=True)
def keys(c,run):
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
        M={g:(n,s_,r) for g,n,s_,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
        yield min(n for n,_,_ in M.values())[-2:],i,s,rt,M
def samples(c,run,M,a,b):
    """{guid: [(ms, x, y, hp %, alive)]}"""
    out=collections.defaultdict(list)
    for g,t,x,y,hp,mx,f in c.execute(f"select guid,t,x,y,hp,max_hp,flags from member_sample where run_id=? and guid in ({','.join(map(str,M))}) and t between ? and ? order by t",(run,a,b)):
        out[g].append((t,x/100,y/100,100*hp/(mx or 1),bool(f&ALIVE)))
    return out
def at(rows,t):
    near=min(rows,key=lambda r:abs(r[0]-t),default=None)
    return near if near and abs(near[0]-t)<=1000 else None
def falls(c,run,s,M,lim):
    """[(fall ms, guid, ready)]: the killing damage row before each `died` (a priest's `died` is written when its spirit leaves)."""
    out=[]
    for t,g,p in c.execute(f"select t,guid,payload from event_row where run_id=? and t between ? and ? and feature='death' and type='died' and guid in ({','.join(map(str,M))}) order by t",(run,s,s+(lim+20)*1000)):
        k=c.execute('select max(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(run,g,t-40000,t+50)).fetchone()[0]
        ft=k or t
        if ft<s+lim*1000: out.append((ft,g,json.loads(p).get('ready',{})))
    return sorted(out)
@functools.lru_cache(maxsize=None)
def spell(i):
    if not i: return 'melee'
    r=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','--json','get','SpellName','--id',str(i)],capture_output=True,text=True)
    try:
        d=json.loads(r.stdout); d=d[0] if isinstance(d,list) else d; return d['Name']
    except Exception: return str(i)
