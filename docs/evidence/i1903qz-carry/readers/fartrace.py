"""Every Arc Lightning a Stormbound Mystic of the corridor began 30 yd or more from the tank: whether the tank stood or carried the pack on, how long it had
stood off, what the tank's pull took in that time, and why nobody kicked. usage: fartrace.py NAME=ARCHIVE=PICKLE ... (the pickle: ../i1903qz/readers/ourstops.py)"""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
import pickle
def td(x): return next((math.hypot(m['x']-x['x'],m['y']-x['y']) for m in x['mem'].values() if m['role']=='tank'),0)
tot=C.Counter()
for arg in sys.argv[1:]:
    s,p,pk=arg.split('='); d=opendb(p or SETS[s]); rn,=d.execute('select max(run_id) from keystone_run').fetchone()
    U={u:(e,lo) for u,e,lo in d.execute('select id,entry,low from unit')}
    for x in pickle.load(open(pk,'rb')):
        if x['spell']!=1297778 or td(x)<30 or not(4790<=x['x']<=5010 and -4885<=x['y']<=-4830): continue
        t=x['tms']; I=x['inst']
        k,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(rn,I)).fetchone()
        ch=[(tt,json.loads(pl)) for tt,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type in('chain','stand') and t between ? and ? order by t",(rn,I,t-60000,t))]
        place='?'
        for tt,j in ch:
            if j.get('result') in('regroup','target','begin'): place='carry'
            if j.get('result')=='collapse_begin': place='stand'
        tk,=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
        T=d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,tk,t-45000,t+500)).fetchall()
        me=[(tt,a/100,b/100) for tt,u,a,b in d.execute('select t,unit,x,y from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(rn,I,t-45000,t+500)) if U[u]==(x['entry'],x['guid'])]
        off=0
        for tt,a,b in reversed(me):
            q_=min(T,key=lambda z:abs(z[0]-tt)); 
            if math.hypot(a-q_[1]/100,b-q_[2]/100)<20: break
            off=(t-tt)/1000
        pulls=[(round((tt-t)/1000,1),j['result'],j['entry'],round(j['creature_yd'])) for tt,j in ch if j.get('result') in('pull_in','pull_trailing','stack_caster') and tt>t-25000]
        why=next((e[3].get('why') for e in x['ev'] if e[2]=='kick_unassigned'),'')
        tot[(place,x['end'])]+=1
        print(f"{s} key {k} (instance {I}) {x['route'][-8:]} {x['t']} s, {place}: tank {td(x):.0f} yd, nearest member {x['nearest'] or 0:.0f}, 20 yd or more off for {off:.0f} s, {x['end']} {x.get('by') or ''} {x.get('share') or ''}{' KILLS' if x.get('kill') else ''} | tank's pull and walk {pulls} | {why}")
print(dict(tot))
