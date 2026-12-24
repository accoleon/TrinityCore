"""First 300 s per key: tank deaths, lowest health, damage taken; healing; member deaths; spender choice in Avenging Wrath; Hemostasis; procs."""
import sys; BA=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
sys.argv=['x']
from cmpk import *; A=BA
import bisect
def tl(e):
    return [x[0] for x in e],[x[1] for x in e]
def at(T,t):
    i=bisect.bisect_right(T[0],t)-1; return T[1][i] if i>=0 else 0
R={0:defaultdict(list),1:defaultdict(list)}; HEMO={0:Counter(),1:Counter()}; LOWS={0:defaultdict(list),1:defaultdict(list)}
for side in(0,1):
  for db in A[side].split(','):
    o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
    for P in o.parties(24):
        g={v['spec']:k for k,v in P.members.items()}; b,h=g[BL],g[HP]; lo,hi=P.start,min(P.last,P.start+300000); add=lambda k,v:R[side][k].append(v)
        dead=lambda who:len(o.q('select t from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',P.run,who,lo,hi))
        add('Blood deaths',dead(b)); add('Holy deaths',dead(h)); add('other members\' deaths',sum(dead(k) for k in P.members if k not in(b,h)))
        s=[100*x/y for x,y in o.q('select hp,max_hp from member_sample where run_id=? and guid=? and max_hp>0 and hp>0 and t between ? and ?',P.run,b,lo,hi)]
        add('Blood lowest health %',min(s)); add('Blood samples below 35 %, share %',100*sum(x<35 for x in s)/len(s)); add('Blood mean health %',S.mean(s))
        add('Blood health lost M',(o.q('select sum(health_removed) from damage_taken where run_id=? and guid=? and t between ? and ?',P.run,b,lo,hi)[0][0] or 0)/1e6)
        add('Blood damage absorbed M',(o.q('select sum(absorbed) from damage_taken where run_id=? and guid=? and t between ? and ?',P.run,b,lo,hi)[0][0] or 0)/1e6)
        add('Death Strike healing M',(o.q('select sum(effective) from heal_done where run_id=? and guid=? and spell=45470 and t between ? and ?',P.run,b,lo,hi)[0][0] or 0)/1e6)
        add('Death Strike healing incl. overheal M',(o.q('select sum(amount) from heal_done where run_id=? and guid=? and spell=45470 and t between ? and ?',P.run,b,lo,hi)[0][0] or 0)/1e6)
        add('Holy healing done M',(o.q('select sum(effective) from heal_done where run_id=? and guid=? and t between ? and ?',P.run,h,lo,hi)[0][0] or 0)/1e6)
        add('members\' health lost M',(o.q('select sum(health_removed) from damage_taken where run_id=? and guid in (%s) and t between ? and ?'%','.join(str(k) for k in P.members if k!=b),P.run,lo,hi)[0][0] or 0)/1e6)
        c=[(t,s) for t,s,*_ in m.dedupe_casts(m.our_casts(P,h,lo,hi,m.ALL_SOURCES))]; aw=[t for t,s in c if s==31884]
        n=max(1,len(aw)); win=[(s,min(t-w for w in aw if w<=t)) for t,s in c if any(w<=t<=w+18000 for w in aw)]
        add('SotR per AW',sum(s==415091 for s,_ in win)/n); add('WoG per AW',sum(s==85673 for s,_ in win)/n)
        cr=lambda w:o.q('select x,y from creature_sample where run_id=? and t between ? and ?',P.run,w-600,w+600)
        import math
        far=0
        for w in aw:
            p=o.q('select x,y from member_sample where guid=? and run_id=? and t between ? and ? order by abs(t-?) limit 1',h,P.run,w-1000,w+1000,w); q=cr(w)
            far+= bool(p and q and min(math.dist(p[0],z) for z in q)>1500)
        add('AW cast over 15 yd from any creature',far)
        sp1=[(t,s) for t,s in c if s in(415091,85673)]; al=[t for t,w in o.q('select t,what from member_aura where guid=? and run_id=? and spell=223819 and what in(0,1) and t between ? and ?',h,P.run,lo,hi)]
        add('Divine Purpose gained per spender',len(al)/max(1,len(sp1)))
        rm=o.q('select t,what from member_aura where guid=? and run_id=? and spell=374585 and t between ? and ? order by t',b,P.run,lo,hi); up=0;on=None
        for t,w in rm:
            if w==2 and on: up+=t-on;on=None
            elif w!=2 and not on: on=t
        add('Rune Mastery up %',100*up/(hi-lo))
        H=tl([(t,0 if w==2 else (st or 1)) for t,w,st in o.q('select t,what,stacks from member_aura where guid=? and run_id=? and spell=273947 order by id',b,P.run)])
        ds=[t for t,s,*_ in m.dedupe_casts(m.our_casts(P,b,lo,hi,m.ALL_SOURCES)) if s==49998]
        x=[at(H,t-60) for t in ds]; HEMO[side].update(x); add('Hemostasis stacks a Death Strike',S.mean(x))
for k in R[0]:
    x,y=R[0][k],R[1][k]; d=abs(S.mean(y)-S.mean(x)); z=x+y; random.seed(1); c=0
    for _ in range(4000):
        random.shuffle(z); c+=abs(S.mean(z[:len(y)])-S.mean(z[len(y):]))>=d-1e-9
    f=lambda v:' '.join(f'{q:.2f}' if q<10 else f'{q:.0f}' for q in v)
    print(f'{k:40s} before {S.mean(x):7.2f}  after {S.mean(y):7.2f}  chance {c/4000:.3f}  before [{f(x)}] after [{f(y)}]')
print('Hemostasis at Death Strike before',sorted(HEMO[0].items()),'after',sorted(HEMO[1].items()))
