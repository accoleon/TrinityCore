"""hx.py: the healer's own events of every gather that i1903fi's extract.py cut out (/tmp/fi/g_<set>.pkl) -> /tmp/fs/h_<set>.pkl"""
import sys; sys.path.insert(0,'/tmp/fs')
import open_archives,pickle,json
from concurrent.futures import ProcessPoolExecutor
KEEP={('rotation',),('metrics',),('facing',),('spacing',),('owner',),('avoid',),('cooldown',),('dispel',),('controller',),('timeline',),('encounter',),('death',)}
def one(k):
    c=open_archives.con(k); name={n:g for g,n in c.execute('select guid,name from bot')}; out=[]
    for f in pickle.load(open(f'/tmp/fi/g_{k}.pkl','rb')):
        H=[n for n,r in f['role'].items() if r=='h']
        T=[n for n,r in f['role'].items() if r=='t']
        if not H or H[0] not in name: out.append(None); continue
        g=name[H[0]]
        # absolute start: tkey is relative, so find it again from the outcome row
        t0=c.execute("select t from event where subsystem='Group' and feature='pull' and type='capacity' and json_extract(payload,'$.result')='outcome' and json_extract(payload,'$.seq')=? and json_extract(payload,'$.group')=? and json_extract(payload,'$.fight_s')=? limit 1",(f['o']['seq'],f['o']['group'],f['o']['fight_s'])).fetchone()[0]-int(f['o']['fight_s']*1000)
        end=t0+int(f['o']['fight_s']*1000)+1500
        ev=[];pos=[]
        for t,fe,ty,x,y,z,pl in c.execute("select t,feature,type,x,y,z,payload from event where guid=? and t between ? and ? order by t,id",(g,t0-15000,end)):
            s=(t-t0)/1000
            if x is not None: pos.append((s,x,y,z))
            if fe in('damage',) : continue
            if fe=='heal' and ty=='done':
                q=json.loads(pl); ev.append((s,'H',ty,(q['spell'],q['target'],q['amount'],q['effective'],q['overheal'],q['crit'],q['periodic'],q['target_hp'],q['target_max_hp'],q.get('absorbed',0))))
            elif (fe,) in KEEP or fe=='heal': ev.append((s,fe,ty,json.loads(pl)))
        run=c.execute("select run_id from event where t=? limit 1",(end-1500,)).fetchone()
        mp={}
        for n in f['role']:
            if n in name: mp[n]=[((t-t0)/1000,x,y) for t,x,y in c.execute("select t,x,y from event where guid=? and t between ? and ? and x is not null order by t",(name[n],t0-2000,end))]
        out.append(dict(ev=ev,pos=pos,mpos=mp,run=run and run[0],h=H[0],tank=T and T[0],t0=t0))
    pickle.dump(out,open(f'/tmp/fs/h_{k}.pkl','wb')); return k,len(out),sum(len(o['ev']) for o in out if o)
if __name__=='__main__':
    with ProcessPoolExecutor(5) as ex:
        for r in ex.map(one,('dn','dj','df','dd','dg')): print(*r,flush=True)
