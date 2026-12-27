"""ouraim.py ARCHIVE [KEY]: per slam of The Hoardmonger the angle between his direction in the cast and each member a moment before the cast's first sample, the member nearest to it, and his turn from the sample before; members' places are interpolated, so a clear aim is under 0.12 rad"""
import sqlite3,sys,math,collections,statistics as S
dif=lambda a,b:abs((a-b+math.pi)%(2*math.pi)-math.pi)
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
u=','.join(str(x) for x, in c.execute('select id from unit where entry=241812')); lab={250:'tank',65:'healer'}; near=collections.Counter(); tank=[]; best=[]; turn=[]
def at(g,t):
    a=c.execute('select t,x,y from member_sample where guid=? and t<=? order by t desc limit 1',(g,t)).fetchone(); b=c.execute('select t,x,y from member_sample where guid=? and t>? order by t limit 1',(g,t)).fetchone()
    if not a or not b or b[0]-a[0]>2500: return None
    f=(t-a[0])/(b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem=c.execute('select guid,spec,name from keystone_member where keystone_run=?',(kid,)).fetchall()
    if len(sys.argv)>2 and not mem[0][2].endswith(sys.argv[2]): continue
    prev=None
    for b in c.execute(f"select t,o,spell,x,y from creature_sample where run_id=? and instance_id=? and unit in ({u}) order by t",(run,inst)).fetchall():
        if b[2] in(1234021,1235129) and prev and prev[2] not in(1234021,1235129):
            v=[]
            for dt in range(-1000,1,100):
                a=[(dif(math.atan2(p[1]-b[4],p[0]-b[3]),b[1]/1000),lab.get(sp,'dps')) for g,sp,n in mem if (p:=at(g,b[0]+dt))]
                if a: v.append((min(a),dict((r,x) for x,r in sorted(a,reverse=True))))
            if v:
                m=min(v,key=lambda z:z[0][0]); near[m[0][1] if m[0][0]<.12 else 'nobody']+=1; best.append(m[0][0]); tank.append(min(z[1].get('tank',9) for z in v)); turn.append(dif(b[1]/1000,prev[1]/1000))
                if len(sys.argv)>2: print(round((b[0]-st)/1000,1),b[2],'nearest',m[0][1],round(m[0][0],2),'tank',round(tank[-1],2),'turned',round(turn[-1],2))
        prev=b
print(sys.argv[1].split('/')[-2],'slams',len(best),'nearest',dict(near),'tank within 0.12 rad',sum(x<.12 for x in tank),'median angle to the tank',round(S.median(tank),2) if tank else None)
