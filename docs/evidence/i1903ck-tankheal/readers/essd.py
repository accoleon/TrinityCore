import sys; ARG=['49998']; sys.path.insert(0,'/tmp/ck/r')
exec(open('/tmp/ck/r/ess.py').read().split("def table(")[0].split("sys.path.insert(0,'/tmp/ck/r')")[1])
from collections import Counter
import math
sp=m.Spells(r.master()[1])
PB=reft(433899); V=[e['timestamp'] for e in r.events('Casts','Friendlies') if e.get('sourceID')==a and e['type']=='cast' and e['abilityGameID']==433895]
ons=[];p=0
for t,n in zip(*PB):
    if n and not p: ons.append(t)
    p=n
E=[t for t,n in zip(*reft(433925)) if n]
def delays(ons,V): 
    out=[]
    for i,t in enumerate(ons):
        x=[v for v in V if v>=t-20]; 
        if x: out.append((x[0]-t)/1000)
    return out
q=lambda x:[round(sorted(x)[int(len(x)*f)],1) for f in(.1,.25,.5,.75,.9,.97)]
print('LOG proc buff gained',len(ons),'per min %.1f'%(len(ons)/30.5),'proc->VS s',q(delays(ons,V)))
rem=[20-(v-max([e for e in E if e<v-150] or [0]))/1000 for v in V]
gi=reft(434153); rr=[x for x,v in zip(rem,V) if not at(gi,v-50)]
print('LOG Essence s left at VS outside Gift',q(rr),'n',len(rr))
N=0;Wn=Counter();D=[];OR=[];cases=[];mins=0;n_on=0
for db in('a15','a16','a17','w1'):
  o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
  for P in o.parties(24):
    g=[k for k,v in P.members.items() if v['spec']=='DeathKnight-Blood'][0]
    ev=lambda s:o.q('select t,what,stacks from member_aura where guid=? and run_id=? and spell=? and t>=? order by id',g,P.run,s,P.start)
    e=ev(433925); pb=ev(433899); G=tl([(t,0 if w==2 else 1) for t,w,_ in ev(434153)]); PBT=tl([(t,0 if w==2 else 1) for t,w,_ in pb])
    c=[(t,s) for t,s,*_ in m.dedupe_casts(m.our_casts(P,g,P.start,P.last))]; vs=[t for t,s in c if s==433895]
    on=[t for t,w,_ in pb if w==0]; n_on+=len(on); D+=delays(on,vs); mins+=(P.last-P.start)/60000
    ap_=[t for t,w,_ in e if w!=2]
    OR+=[20-(v-max([x for x in ap_ if x<v-150] or [0]))/1000 for v in vs if not at(G,v-50) and at(tl([(t,0 if w==2 else 1) for t,w,_ in e]),v-50)]
    for t,w,_ in e:
        if w!=2 or not o.q('select 1 from member_sample where guid=? and run_id=? and t between ? and ? and hp>0 limit 1',g,P.run,t-3000,t): continue
        N+=1
        proc=any(at(PBT,t-k*1000) for k in range(1,11))
        near=0;tot=0;casts=[s for x,s in c if t-10000<=x<=t]
        for k in range(1,11):
            me=o.q('select x,y from member_sample where guid=? and run_id=? and t between ? and ? limit 1',g,P.run,t-k*1000-500,t-k*1000+500); cr=o.q('select x,y from creature_sample where run_id=? and t between ? and ?',P.run,t-k*1000-500,t-k*1000+500)
            if me: tot+=1; near+=any(math.dist(me[0],z)<=700 for z in cr)
        Wn[('proc held' if proc else 'no proc','creature in 7 yd >=3 s' if near>=3 else 'none near')]+=1
        if P.start+300000>t and db=='w1': cases.append((P.suffix,round((t-P.start)/1000),proc,near,Counter(sp.name(s) for s in casts).most_common(6)))
print('OURS proc per min %.1f'%(n_on/mins),'proc->VS s',q(D),'Essence s left at VS outside Gift',q(OR),'n',len(OR)); print('drops',N,'per 30 min %.1f'%(N*30/mins),Wn)
for x in cases: print(x)
