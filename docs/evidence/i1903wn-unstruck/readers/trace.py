"""trace.py FILE.sqlite KEY FROM TO [GUIDPART]: creatures near a member: a line a creature sample with target and yards, with every damage/heal/taunt cast of the party on it before the tank's first blow, and the members' event rows."""
from unstruck import *
f,k,a,b=sys.argv[1:5];a,b=float(a),float(b)
K=next(K for K in keys(f) if K['label'].split()[1]==k);c=sqlite3.connect(f'file:{f}?mode=ro',uri=True);S=K['start'];un=K['unit'];M=K['members'];F,A=first(K)
s=lambda g:SP.get(M[g][1],g)
out=[]
D=lambda p,q:((p[0]-q[0])**2+(p[1]-q[1])**2)**.5
pos=lambda g,t:(lambda p:(p[1],p[2]))(near(K,g,t))
tk=tankof(K);he=next(g for g in M if M[g][2]=='healer')
pn={i:g for g in M for i,(e,n) in un.items() if n==M[g][0]}
last={}
for t,u,x,y,hp,mh,tg in c.execute('select t,unit,x/100.0,y/100.0,hp,max_hp,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(K['run'],K['instance'],S+a*1000,S+b*1000)):
    if not tg: continue
    T=(t-S)/1000;v=pn.get(tg);key=(v,T<F.get(u,1e9))
    if last.get(u,(None,-9))[0]!=key or T-last[u][1]>=1.9: last[u]=(key,T);out.append((T,f"  {un[u][1]} {u} on {s(v) if v else tg} {'UNSTRUCK' if key[1] else ''} yd to tank {D((x,y),pos(tk,T)):.0f} healer {D((x,y),pos(he,T)):.0f}"))
for u,by in A.items():
    for g,(t,sp) in by.items():
        if a<=t<=b: out.append((t,f"FIRST damage {s(g)} {sp} on {un[u][1]} {u}"))
for x in K['taken']:
    if a<=x[0]<=b and M[x[1]][2]!='tank': out.append((x[0],f"HIT {s(x[1])} by {un.get(x[2],(0,'?'))[1]} {x[2]} spell {x[4]} {(x[5]+x[6])/(x[9] or 1):.0%} hp after {x[8]/(x[9] or 1):.0%}"))
for t,g,ft,ty,d in K['ev']:
    if a<=t<=b and (ft,ty) in {('rotation','cast_verified'),('rotation','cast'),('heal','cast'),('target','threat_hold'),('target','left_to_tank'),('target','tank_pack'),('controller','defensive_hold'),('controller','external_wait'),('pull','stand'),('pull','chain'),('pull','stand_reason'),('controller','defensive_forecast'),('pull','healer_hold'),('controller','tank_relief'),('target','walk_cost')} and (ty not in('cast_verified','cast') or g in(tk,he)): out.append((t,f"ROW {s(g) if g in M else g} {ft}/{ty} "+' '.join(f'{p}={v}' for p,v in d.items() if p not in('target_guid','x','y','z','map','group','instance'))[:330]))
for t,x in sorted(out): print(f"{t:.2f} {x}")
