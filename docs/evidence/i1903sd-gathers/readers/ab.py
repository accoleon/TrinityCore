# strikes, targets, damage of Razor Dive and Feast of Misery: the logs and ours, per second-window
import sys,sqlite3,collections as C,statistics as S
IDS={'dive':(1238439,1238440),'feast':(1238725,)}
def ours(path):
    d=sqlite3.connect(f'file:{path}?mode=ro',uri=True)
    rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,i,st,lv,rt in d.execute('select id,instance_id,started_ms,level,route from keystone_run where run_id=? order by route',(rn,)).fetchall():
        mem={g:(s,n,r) for g,s,n,r in d.execute('select guid,spec,name,role from keystone_member where keystone_run=?',(k,))}
        yield d,rn,k,i,st,lv,rt,mem
if __name__=='__main__':
    lo,hi=int(sys.argv[2]),int(sys.argv[3])
    for path in sys.argv[1].split(','):
        for d,rn,k,i,st,lv,rt,mem in ours(f'/tmp/i1903sd-work/db/{path}.sqlite'):
            row=[]
            for nm,ids in IDS.items():
                q=d.execute(f"select (t-{st})/1000.0,guid,original,damage,health_removed,absorbed,kind,max_hp,source,spell from damage_taken where run_id=? and instance_id=? and spell in ({','.join(map(str,ids))}) and t between ? and ? order by t",(rn,i,st+lo*1000,st+hi*1000)).fetchall()
                per=C.Counter(); n=C.Counter()
                for t,g,o,dm,hr,ab,kd,mh,s,sp in q:
                    per[g]+=(hr or 0)+(ab or 0); n[(sp,kd)]+=1
                o_=[r[2] for r in q if r[2]]
                row.append(f"{nm} {dict(n)} orig med {S.median(o_)/1e3 if o_ else 0:.0f}k per member M {sorted([round(v/1e6,2) for v in per.values()],reverse=True)}")
            dead=[(round((t-st)/1000),mem[g][0]) for t,g in d.execute("select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ?",(rn,i,st+lo*1000,st+hi*1000)) if g in mem]
            print(path,k,rt,lv,'|',' | '.join(row),'| dead',dead)
