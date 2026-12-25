"""One key's second gather, second by second: tank place, creatures fighting within 8/40 yd of the tank and in all, each member's distance to the tank with its health, spell and target distance."""
from base import *
c=open_db(sys.argv[1]); run=int(sys.argv[2]); want=sys.argv[3]; a,b,st_=int(sys.argv[4]),int(sys.argv[5]),int(sys.argv[6])
for n,i,s,rt,M in keys(c,run):
    if n!=want: continue
    G=gathered(c,run,M); print(rt,n,'gathered',[round((g-s)/1000) for g in G]); t=G[1] if len(sys.argv)<8 else s+int(sys.argv[7])*1000
    S=samples(c,run,M,t+a*1000-1000,t+b*1000+1000); tank=[g for g in M if M[g][2]=='tank'][0]; o=sorted(M,key=lambda g:(M[g][2]!='healer',M[g][1])); print('sec  tank            8yd/40yd/all |',' | '.join(str(M[g][1]) for g in o if g!=tank))
    for k in range(a,b,st_):
        x=t+k*1000; T=at(S[tank],x)
        if not T: continue
        cr=c.execute("select unit,x/100.0,y/100.0,hp,max_hp,flags from creature_sample where run_id=? and instance_id=? and t between ? and ? and hp>0 group by unit",(run,i,x-600,x+600)).fetchall()
        d=[math.hypot(q[1]-T[1],q[2]-T[2]) for q in cr]
        print('%+4d %6.0f,%6.0f hp%3.0f %2d/%2d/%2d %4.0fM|'%(k,T[1],T[2],T[3],sum(z<8 for z in d),sum(z<40 for z in d),len(d),sum(q[3] for q in cr)/1e6),' | '.join('%4.0f%s hp%3.0f'%(math.hypot(at(S[g],x)[1]-T[1],at(S[g],x)[2]-T[2]),'' if at(S[g],x)[4] else 'x',at(S[g],x)[3]) if at(S[g],x) else '?' for g in o if g!=tank))
