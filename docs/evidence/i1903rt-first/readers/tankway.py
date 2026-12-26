"""tankway.py DB...: the tank's place every 5 s from 40 to 110 s of the first gather (yards from its place at 45 s) and its yards walked, ours and the log's. usage: uv run --with click python3 tankway.py a.sqlite"""
import sys,os,sqlite3,math
dbs=sys.argv[1:]; sys.argv=['x','24460440','0','115','none']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/lg.py').read())
P=R.positions(); tank=[g for g in pl if pl[g]['role']=='tank'][0]; V=[v for k,v in P.items() if k.startswith(f'{tank}.')][0]
def show(name,pts):
    f=lambda t:min(pts,key=lambda x:abs(x[0]-t)); o=f(45); w=0; last=None
    for x in pts:
        if 45<=x[0]<=105:
            if last and math.dist(last,x[1:3])>1: w+=math.dist(last,x[1:3]); last=x[1:3]
            last=last or x[1:3]
    print(name,'walked 45-105 s %.0f yd;'%w,' '.join(f"{t}:{math.dist(f(t)[1:3],o[1:3]):.0f}" for t in range(40,111,5)),'at 45',[round(q) for q in o[1:3]])
show('log ',[v for v in V if 0<v[0]<120])
for p in dbs:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,i,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
        tk,=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(k,)).fetchone()
        show(f"{os.path.basename(p)[:2]} {k}",[((t-st)/1000,x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,tk,st+36000,st+115000))])
