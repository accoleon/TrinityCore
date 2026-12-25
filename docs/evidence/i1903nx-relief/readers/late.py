"""The second gather: when it was drawn and gathered, when its burst window opened, how many of the party stood within 25 yd of the tank then, and the damage of the first 15 s after
beside the log's best 15 s. python3 late.py <archive> <run>"""
exec(open('/home/accoleon/wowmidnight/stacks/active/i1903nx/tree/docs/evidence/i1903nx-relief/readers/second.py').read().split('c=open_db')[0])
import math
c=open_db(sys.argv[1]); run=int(sys.argv[2])
for n,i,s,rt,M in keys(c,run):
    if rt[4:] not in refs: continue
    ms=','.join(map(str,M)); tank=[g for g in M if M[g][2]=='tank'][0]
    G=[t for t, in c.execute("select t from event_row where run_id=? and type='chain' and payload like '%%\"result\":\"gathered\"%%' and guid in (%s) order by t"%ms,(run,))]
    if len(G)<2: print(rt[4:],n,'no second gather'); continue
    t=G[1]; B=[b for b, in c.execute("select t from event_row where run_id=? and type='burst_window' and payload like '%%\"opened\"%%' and instance_id=? and t>? order by t",(run,i,t-12000))]
    S=samples(c,run,M,t-1000,t+1000); T=at(S[tank],t); near=[M[g][1] for g in M if g!=tank and at(S[g],t) and T and math.hypot(at(S[g],t)[1]-T[1],at(S[g],t)[2]-T[2])>25]
    dead=[M[g][1] for g in M if at(S[g],t) and not at(S[g],t)[4]]
    d=c.execute("select sum(amount) from damage_done where run_id=? and guid in (%s) and t between ? and ?"%ms,(run,t,t+15000)).fetchone()[0] or 0
    print(rt[4:],n,'gathered %.0f, burst %s, beyond 25 yd %s, dead %s, first 15 s %.0fM = %.2f of the log'%((t-s)/1000,'+%.1f'%((B[0]-t)/1000) if B else 'none',near or '-',dead or '-',d/1e6,d/logbest(rt[4:],15)))
