"""Members held by the patrol rule (way round) while the tank draws or fights: per key and gather, seconds held (back, hold, patrol_ahead) with creatures fighting, and the largest distance to the tank."""
from base import *
c=open_db(sys.argv[1]); run=int(sys.argv[2]); tot=0
for n,i,s,rt,M in keys(c,run):
    tank=[g for g in M if M[g][2]=='tank'][0]; ms=','.join(map(str,M)); S=samples(c,run,M,s,s+260000); out=[]
    for g in M:
        since=None; why=''
        for x,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='way' and type='round' and t between ? and ? order by t",(run,g,s,s+260000)):
            j=json.loads(p); r=j.get('result') or j.get('reason') or j.get('why') or j.get('what')
            if r in('back','hold','patrol_ahead','wait'):
                if since is None: since=x; why=r
            elif since is not None:
                d=[math.hypot(a[1]-b[1],a[2]-b[2]) for a in S[g] if since<=a[0]<=x and (b:=at(S[tank],a[0]))]
                f=c.execute("select count(*) from creature_sample where run_id=? and instance_id=? and t between ? and ? and hp>0",(run,i,since,x)).fetchone()[0]
                if x-since>2000 and f and d and max(d)>40: out.append((round((since-s)/1000),round((x-since)/1000),M[g][1],round(max(d)))); tot+=(x-since)/1000
                since=None
    print(rt[4:],n,sorted(out))
print('seconds held beyond 40 yd in all',round(tot))
