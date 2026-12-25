# what holds the members Pulverize hits: the auras of duration on them at the cast's begin and end, since when. usage: rooted.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); A=C.Counter(); L=[]
print('what values',d.execute("select what,count(*) from member_aura where run_id=? group by 1",(run,)).fetchall())
top=C.Counter()
for t,g,inst in d.execute("select t,guid,instance_id from damage_taken where run_id=? and spell=1240280",(run,)).fetchall():
    au=d.execute("select spell,what,(t-?)/1000.0,duration_ms from member_aura where run_id=? and guid=? and t between ? and ? order by t",(t,run,g,t-20000,t+3000)).fetchall()
    on={}
    for s,w,dt,du in au:
        if dt<=0:
            on.setdefault(s,[]).append((w,round(dt,1),du))
    for s in on: top[s]+=1
    x=[(s,v) for s,v in on.items() if s in(1241463,1241464,1241465,1241466,1241462)]; L.append((inst,x))
print(top.most_common(60))
for l in L[:12]: print(l)
