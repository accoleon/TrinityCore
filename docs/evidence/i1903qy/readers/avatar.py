"""avatar.py: the Avatars of the snow field: engaged, dead, how many others lived at 25/50/75% of its life, the health share it had left when the last of the others died, and the share of each dealer's damage on it"""
import sys,json,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
def one(n,a,b,d):
    U={}
    for t,sp,npc,key,am in d:
        if npc in(246591,0,None): continue
        u=U.setdefault((npc,key),[t,t,0,C.Counter()]); u[1]=t; u[2]+=am; u[3][sp[:4]]+=am
    for (npc,k),(s,e,h,by) in sorted(U.items(),key=lambda x:x[1][0]):
        if npc not in(241869,241911) or h<5e6: continue
        oth=[v for kk,v in U.items() if kk!=(npc,k) and v[2]>4e6]
        alive=lambda t: sum(v[0]<=t<=v[1] for v in oth)
        last=[v[1] for v in oth if v[0]<e-5 and v[1]<e and v[1]>s]
        lt=None
        for t in range(int(s),int(e)):
            if alive(t)<=1 and t>s+15: lt=t;break
        rest=sum(x[4] for x in d if x[3]==k and lt and x[0]>=lt)
        mid=[x for x in d if lt and s<=x[0]<lt]; tot=C.Counter();on=C.Counter()
        for x in mid: tot[x[1][:4]]+=x[4]; on[x[1][:4]]+=x[4]*(x[3]==k)
        print(f"  {n} {'Avatar ' if npc==241869 else 'Rumbler'} {s:.0f}-{e:.0f} {e-s:.0f}s {h/1e6:.0f}M others at start {alive(s+3)} 25% {alive(s+(e-s)*.25)} 50% {alive(s+(e-s)*.5)} 75% {alive(s+(e-s)*.75)}; alone from {lt} with {rest/1e6:.0f}M left; share before that {({m:round(on[m]/tot[m],2) for m in tot if tot[m]>1e6})}")
R=json.load(open('/tmp/qy/ref21.json')); one('log+21',570,735,[(x[0],x[1],x[2],x[3],x[5]) for x in R['done'] if 570<=x[0]<735])
R=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/ref.json')); one('log+24',640,795,[(x[0],x[1],x[2],x[3],x[5]) for x in R['done'] if 640<=x[0]<795])
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    if P['lv']!=20: continue
    o=keys.build(P); pl=o['pulls']; f=lambda r: min(x[0] for x in pl[r]) if pl.get(r) else None
    A=[f(r) for r in(16,17) if f(r)]; B=[f(r) for r in(25,26,27) if f(r)]
    a,b=min(A),min(B)
    print(S,P['s'],{r:(round(min(x[0] for x in pl[r])-a),len(pl[r])) for r in range(16,25) if pl.get(r)})
    one(S+' '+P['s'],a,b,[(e[0],P['mem'].get(e[1]),e[4].get('target_entry'),e[4].get('target_guid'),e[4]['amount']) for e in P['ev'] if e[2]=='damage' and e[3]=='done' and e[1] in P['mem'] and a<=e[0]<b])
