"""packed.py DB...: creatures of the first gather in the fight and within 12 yd of the tank, by 2 s from 30 to 60, ours and the log's. usage: uv run --with click python3 packed.py a.sqlite"""
import sys,os,sqlite3,math
dbs=sys.argv[1:]; sys.argv=['x','24460440','0','70','none']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/lg.py').read())
P=R.positions(); tank=[g for g in pl if pl[g]['role']=='tank'][0]
print('position keys',list(P)[:3])
def at(k,t): return R.near(k,t,3.0)
line=[]
for t in range(28,62,2):
    a=at((tank,1),t) or at(tank,t); n=m=0
    for k in first:
        if first[k]>t or last[k]<t: continue
        m+=1; b=at(k,t)
        if a and b and math.dist(a[:2],b[:2])<=12: n+=1
    line.append(f"{t}:{n}/{m}")
print('log ',' '.join(line))
for p in dbs:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    ue={r[0]:r[1] for r in d.execute('select id,name from unit')}
    for k,i,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
        tk,=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(k,)).fetchone(); line=[]
        cc=[(u,b,e or 9e15) for u,b,e in d.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?',(rn,i,st+60000)) if ue[u] not in('Timid Treehopper','Past Self','Snake','Starvation Effigy')]
        for t in range(28,62,2):
            a=d.execute('select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t limit 1',(rn,tk,st+t*1000,st+t*1000+1500)).fetchone()
            pos={u:(x,y) for u,x,y in d.execute('select unit,x,y from creature_sample where run_id=? and instance_id=? and t between ? and ?',(rn,i,st+t*1000,st+t*1000+1000))}
            live=[u for u,b,e in cc if b<=st+t*1000<e]; far=[u for u in live if a and u in pos and math.dist(a,pos[u])>1200]
            line.append(f"{t}:{len([u for u in live if u in pos])-len(far)}/{len(live)}")
            if t==44: late=[ue[u][:10]+' %d yd'%(math.dist(a,pos[u])/100) for u in far]
        print(os.path.basename(p)[:2],k,' '.join(line),'| far at 44:',late)
