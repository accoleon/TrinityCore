"""attempts.py: each time Avatar of Determination of the ridge (route pull of The Winter Squall's neighbour) enters the fight, over both sets."""
import json,sqlite3,re,tomllib,collections,statistics as st
G=open('/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide').read()
RP=next(p for p in tomllib.load(open('/home/accoleon/wowmidnight/tools/mplus-run/dungeons/den-of-nalorakk.toml','rb'))['place'] if p['name']=='ridge')['pulls']
def spawns(r,ns): 
    d={int(m[1]):{int(x) for x in m[2].split(',')} for m in re.finditer(rf'^route keystone/{re.escape(r)} (\d+) spawn ([\d,]+)',G,re.M)}
    return set().union(*[d.get(n,set()) for n in ns])
RIDGEAV=12195086
out=[]
for setn,rep,db in (('nd','/home/accoleon/wowmidnight-runtime/evidence/i1903nd/report-whole/report.json','/tmp/nd.sqlite'),('mb','/home/accoleon/wowmidnight-runtime/evidence/i1903mb/report/report.json','/tmp/mb.sqlite')):
    r=json.load(open(rep)); keys=next(iter(r['sets'].values()))['keys']; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=c.execute('select max(run_id) from run').fetchone()[0]
    s0={}
    for i,t in c.execute("select json_extract(payload,'$.instance_id'),t-json_extract(payload,'$.elapsed_ms') from event where run_id=? and feature='run' and type='keystone' and json_extract(payload,'$.result')='running'",(run,)): s0.setdefault(i,t)
    for k in (keys if isinstance(keys,list) else keys.values()):
        i=k['instance']; z=s0[i]; mine=spawns(k['route'],RP[k['route']])
        sp=dict(c.execute("select json_extract(payload,'$.guid'),json_extract(payload,'$.spawn_id') from event where run_id=? and feature='pull' and type='engaged' and json_extract(payload,'$.instance_id')=?",(run,i)))
        cc=[((x-z)/1000,((y or 1<<60)-z)/1000,sp.get(g,0),n,by) for x,y,g,n,by in c.execute("select begin_ms,end_ms,u.guid,u.name,end_by from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and u.entry!=246591",(run,i))]
        cc=[x for x in cc if x[2]]
        names={g for g,n in c.execute('select guid,name from bot') if n.endswith(k['key'])}
        died=[((t-z)/1000,g) for t,g in c.execute(f"select t,guid from event where run_id=? and feature='death' and type='died' and guid in ({','.join(map(str,names))}) order by t",(run,))]
        rev=[((t-z)/1000,g) for t,g in c.execute(f"select t,guid from event where run_id=? and feature='death' and type='revived' and guid in ({','.join(map(str,names))}) order by t",(run,))]
        ha=sorted({round((t-z)/1000) for t, in c.execute(f"select t from event where run_id=? and feature='controller' and type='order' and json_extract(payload,'$.kind')='lust' and json_extract(payload,'$.state') in ('fired','landed') and guid in ({','.join(map(str,names))})",(run,))})
        for a,b,s,n,by in sorted(x for x in cc if x[2]==RIDGEAV):
            if b-a<5: continue
            b=min(b,2000)
            left={x[2]:x[3] for x in cc if x[0]<=a<x[1] and x[2] not in mine}
            peak=max(len({x[2] for x in cc if x[0]<=t<x[1]}) for t in range(int(a),int(min(b,a+60))+1))
            ids={'dead':0}
            down=sum(1 for g in names if (lambda d,v:(max(d) if d else -1)>(max(v) if v else -1))([t for t,q in died if q==g and t<a],[t for t,q in rev if q==g and t<a]))
            d=[t for t,q in died if a<=t<=b+3]
            hs=[h for h in ha if a-40<h<b]
            out.append((setn,k['key'],k['route'],round(a),round(b-a),by,len(left),peak,hs[0]-round(a) if hs else None,down,len(d),[round(t-a) for t in d][:5]))
print('set key route avatar_from_s lasts end left_of_earlier_pulls most_in_first_60s haste_rel_s down_at_begin deaths death_rel_s')
for o in out: print(*o)
def show(t,f):
    x=[o for o in out if f(o)]
    if x: print(f"{t}: {len(x)} attempts, Avatar killed {sum(o[5]=='killed' for o in x)}, wiped/lost (3+ deaths) {sum(o[10]>=3 for o in x)}, no death {sum(o[10]==0 for o in x)}, deaths mean {st.mean(o[10] for o in x):.1f}, Avatar s (killed) {sorted(o[4] for o in x if o[5]=='killed')}")
for s in ('nd','mb','both'):
    f=lambda o,s=s: s in('both',o[0])
    print('##',s)
    show('left 0-4, haste',lambda o:f(o) and o[6]<=4 and o[8] is not None); show('left 0-4, no haste',lambda o:f(o) and o[6]<=4 and o[8] is None)
    show('left 5+, haste',lambda o:f(o) and o[6]>4 and o[8] is not None); show('left 5+, no haste',lambda o:f(o) and o[6]>4 and o[8] is None)
    show('left 0',lambda o:f(o) and o[6]==0)
