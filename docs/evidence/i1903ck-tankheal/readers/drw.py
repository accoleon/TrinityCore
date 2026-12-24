import sys; A=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
from collections import Counter,defaultdict
import statistics as S, math
sp=m.Spells({})
for grp in A:
  R=defaultdict(list); CC=Counter(); n=0; rows=[]
  for db in grp.split(','):
    o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
    for P in o.parties(24):
        g=[k for k,v in P.members.items() if 'Blood' in v['spec']][0]
        ch=[x['stand'] for _,x in P.chains().items() if x['stand'] and x['pack']>=8]
        if len(ch)<2: continue
        lo=ch[1]; c=[(t,s) for t,s,*_ in m.dedupe_casts(m.our_casts(P,g,P.start,P.last))]; n+=1
        d=[t for t,s in c if s==49028 and t>lo-25000][:1]
        CC.update(sp.name(s) for t,s in c if lo<=t<=lo+75000)
        dt=(d[0]-lo)/1000 if d else 99; w=d[0] if d else lo
        boils=[t for t,s in c if s==50842 and w<=t<=w+16000]
        hit=o.q('select count(*) from damage_done where guid=? and run_id=? and spell=50842 and t between ? and ?',g,P.run,w,w+16000)[0][0]
        bh=o.q('select count(*)*1.0/count(distinct t/400) from damage_done where guid=? and run_id=? and spell=50842 and (source is null or source=0) and t between ? and ?',g,P.run,lo,lo+75000)[0][0]
        s16=o.q('select sum(amount) from damage_done where guid=? and run_id=? and t between ? and ?',g,P.run,w,w+16000)[0][0] or 0
        R['DRW after stand s'].append(dt); R['boils in DRW'].append(len(boils)); R['targets per own boil'].append(bh or 0); R['Blood M in DRW 16 s'].append(s16/1e6)
        pre=o.q('select sum(amount) from damage_done where guid=? and run_id=? and t between ? and ?',g,P.run,lo-20000,lo)[0][0] or 0; R['Blood M 20 s before the stand'].append(pre/1e6)
        pp=o.q('select sum(amount) from damage_done where run_id=? and t between ? and ? and guid in (%s)'%','.join(map(str,P.members)),P.run,lo-20000,lo+75000)[0][0]; R['party M -20..75'].append(pp/1e6); R['Blood M -20..75'].append((o.q('select sum(amount) from damage_done where guid=? and run_id=? and t between ? and ?',g,P.run,lo-20000,lo+75000)[0][0] or 0)/1e6)
  print('==',grp,n); [print(f'{k:30s} {S.mean(v):.1f}',[round(x,1) for x in v]) for k,v in R.items()]
  print({k:round(v/n,1) for k,v in CC.most_common(20)})
