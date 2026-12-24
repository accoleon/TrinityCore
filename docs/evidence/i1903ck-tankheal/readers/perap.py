import sys; ARG=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
src=open('/tmp/ck/r/ess.py').read().split("sys.path.insert(0,'/tmp/ck/r')")[1].replace('ARG[0]','49998')
pre,post=src.split("rows=[]\nfor e in r.events")[0],None
exec(pre)
sp=m.Spells(r.master()[1])
import collections
L=collections.defaultdict(list); O=collections.defaultdict(list)
pets=set(r.owner())
for e in r.events('DamageDone','Friendlies'):
    if e['type']!='damage' or e['hitType']!=1: continue
    src_=e.get('sourceID'); own=src_==a or r.owner().get(src_)==a
    if own: L[(src_!=a,e['abilityGameID'],at(G1,e['timestamp']-60))].append((e['amount']+e.get('absorbed',0))/at(A,e['timestamp']+1))
for db in('a17',):
  o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
  for P in o.parties(24):
    g=[k for k,v in P.members.items() if v['spec']=='DeathKnight-Blood'][0]
    g1=tl([(t,0 if w==2 else 1) for t,w,st in o.q('select t,what,stacks from member_aura where guid=? and run_id=? and spell=? order by id',g,P.run,434153)])
    w=tl(o.q('select t,ap/1000.0 from damage_white where guid=? and run_id=? and ap>0 order by t',g,P.run))
    for t,s,am,fl,src_ in o.q('select t,spell,amount+absorbed,flags,source from damage_done where guid=? and run_id=? and t>=?',g,P.run,P.start):
        if fl&2: continue
        x=at(w,t+1)
        if x: O[(bool(src_),s or 1,at(g1,t-60))].append(am/x)
for k in sorted(L,key=lambda k:-sum(L[k])):
    if k in O and len(L[k])>15: print(f"{'pet ' if k[0] else ''}{sp.name(k[1])[:24]:24s} {k[1]} gift {k[2]} n {len(L[k])}/{len(O[k])} log median {S.median(L[k]):.2f} mean {S.mean(L[k]):.2f} ours {S.median(O[k]):.2f} {S.mean(O[k]):.2f} ratio med {S.median(O[k])/S.median(L[k]):.2f} mean {S.mean(O[k])/S.mean(L[k]):.2f}")
