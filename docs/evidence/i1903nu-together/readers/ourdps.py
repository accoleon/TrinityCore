import sys,collections
from common import *
c=open_db(sys.argv[1]); want=int(sys.argv[2]); hi=int(sys.argv[3]); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for n,i,s,rt,M in keys(c,run):
    if i!=want: continue
    for g in sorted(M,key=lambda g:M[g][1]):
        A=collections.Counter();H=collections.Counter()
        for sp,a in c.execute('select spell,amount from damage_done where run_id=? and guid=? and t between ? and ?',(run,g,s,s+hi*1000)): A[sp]+=a;H[sp]+=1
        print('OURS',M[g],f"{sum(A.values())/1e6:.0f}M"); print('   dmg',', '.join(f"{spell(k)} {v/1e6:.1f}({H[k]})" for k,v in A.most_common(14)))
        C=collections.Counter();CT=collections.defaultdict(list)
        for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and type in ('cast_verified','cast_unverified')",(run,g,s,s+hi*1000)):
            p=json.loads(p); C[p['spell']]+=1; CT[p['spell']].append(round((t-s)/1000))
        print('   casts',', '.join(f"{spell(k)} {v}{CT[k][:8] if v<=8 else ''}" for k,v in C.most_common(26)))
