"""How full the five members' long cooldowns are as the second gather begins: share ready of every ability of 60 s and more a member casts in the key, the logs at the first
hit of the four Curious Yearlings, ours at the Spirit's fight begin."""
import pickle,sys,json,subprocess,collections as C,statistics as S
from ab import ours
CD={}
def rec(sp):
    if sp not in CD:
        o=json.loads(subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','--json','find','SpellCooldowns','--where',f'SpellID={sp}'],capture_output=True,text=True).stdout or '[]')
        o=o if isinstance(o,list) else o.get('rows',o.get('matches',[])); o=[r.get('fields',r) for r in o]
        CD[sp]=max([max(r['RecoveryTime'],r['CategoryRecoveryTime']) for r in o] or [0])/1000
    return CD[sp]
def share(casts,at):
    n=rdy=0; L=[]
    for (w,sp),ts in casts.items():
        if rec(sp)<60: continue
        ts.sort(); gaps=[b-a for a,b in zip(ts,ts[1:]) if b-a>3]; cd=min(gaps+[rec(sp)]); b=[t for t in ts if t<at]
        n+=1; ok=not b or at-b[-1]>=cd; rdy+=ok
        if not ok: L.append((w,sp,round(b[-1]+cd-at)))
    return rdy,n,L
if __name__=='__main__':
    for r in ('23320902','24460440','23351536','24953478','26968381'):
        o=pickle.load(open(f'../ref/{r}.pkl','rb')); ac=o['actors']; pl=o['players']
        hits=[t for t,e in o['DamageDone','Friendlies'] if ac.get(e.get('targetID'),(0,))[0]==241809]
        # the second gather: first Yearling hit after 80 s
        at=min(t for t in hits if t>80)
        c=C.defaultdict(list)
        for t,e in o['Casts','Friendlies']:
            if e.get('type')=='cast' and e.get('sourceID') in pl: c[e['sourceID'],e['abilityGameID']].append(t)
        a=share(c,at); print('log',r,f'{at:.0f} s',f'{a[0]}/{a[1]} ready',[(pl[w] if not isinstance(pl[w],dict) else pl[w].get('spec'),s,x) for w,s,x in a[2]][:0])
    for p in ('rv','rs'):
        for d,rn,k,i,st,lv,rt,mem in ours(f'/tmp/i1903sd-work/db/{p}.sqlite'):
            b=[x for x, in d.execute("select c.begin_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.guid like '%E5' and u.name='Spirit of Hunger'",(rn,i))]
            if not b: continue
            c=C.defaultdict(list)
            for t,g,pl in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='rotation' and type='cast_verified'",(rn,i)):
                q=json.loads(pl); c[g,q.get('spell')].append((t-st)/1000)
            at=(b[0]-st)/1000-10; a=share(c,at); print(p,k,lv,rt[-8:],f'{at:.0f} s',f'{a[0]}/{a[1]} ready')
