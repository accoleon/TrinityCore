import sys; sys.path.insert(0,'readers'); sys.dont_write_bytecode=True
import mj
s,k,who,t,a,b=sys.argv[1:7]; t=float(t); a=float(a); b=float(b); W=int(sys.argv[7]) if len(sys.argv)>7 else 260
P=next(mj.load('pk/'+s,[k]))
for e in P['ev']:
    if t+a<=e[0]<=t+b and (P['mem'].get(e[1])==who or (e[1] is None and e[2]!='metrics')) and (e[2],e[3]) not in(('damage','done'),('damage','white'),('metrics','aura'),('pull','stand_pack'),('spacing','geometry'),('damage','pet_white'),('heal','cast')):
        d=e[4]
        if e[2]=='damage' and e[3]=='taken': print(f"{e[0]-t:6.2f} HIT {d['source']} {d['spell']} dmg {100*d['damage']/d['max_hp']:.0f}% abs {100*d['absorbed']/d['max_hp']:.0f}% -> hp {100*d['hp']/d['max_hp']:.0f}%"); continue
        if e[2]=='heal' and e[3]=='done':
            continue
        x=f"({e[5]:.0f},{e[6]:.0f}) " if e[5] is not None else ''
        print(f"{e[0]-t:6.2f} {x}{e[2]}.{e[3]} {str({k:v for k,v in d.items() if v not in('',0,None,False) and k not in('group','instance_id','instance','party','site')})[:W]}")
