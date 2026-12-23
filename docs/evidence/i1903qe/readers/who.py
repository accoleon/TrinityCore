import pickle,sys,math
f,mem,t0,t1,hx,hy=sys.argv[1],sys.argv[2],*map(float,sys.argv[3:7])
P=pickle.load(open(f,'rb'));lx=None
SK={('damage','done'),('damage','white'),('metrics','aura'),('heal','learn_cast'),('damage','taken'),('damage','pet_white'),('rotation','cast_verified'),('timeline','entry'),('timeline','deadly'),('heal','done'),('heal','projection'),('rotation','cast_unverified'),('pull','stand_pack')}
for s,g,ff,y,d,x,z in P['ev']:
    if t0<=s<=t1 and P['mem'].get(g)==mem and x and (ff,y) not in SK:
        yd=math.hypot(x-hx,z-hy)
        dd={k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k not in('group','instance_id','party','bot')}
        print(f"{s:7.2f} [{x:.1f},{z:.1f}] {yd:5.1f} {ff}.{y} "+' '.join(f'{k}={v}' for k,v in dd.items())[:330])
