import sys,math; sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
for d in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{d}/p'):
    o=keys.build(P); cls=o['cls']; tk=[g for g in P['mem'] if P['mem'][g]=='Blood'][0]; done=0
    for e in P['ev']:
        x=e[4]
        if e[2]!='shelter' or e[3]!='phase' or 'ms_until_calm' not in x: continue
        a=e[0]+x.get('ms_until_wind',0)/1000; b=e[0]+x['ms_until_calm']/1000
        if a<done or b-a>13: continue
        done=b
        idle=sum(1 for s in range(int(a),min(len(cls),int(b)+1)) if cls[s] in('wait','walk'))
        if idle<4: continue
        pos=[(f[5],f[6]) for f in P['ev'] if f[1]==tk and f[5] is not None and a<=f[0]<=b]
        nx=next((f for f in P['ev'] if f[0]>b-2 and f[2]=='pull' and f[3]=='engaged' and f[1]==tk),None)
        if pos and nx:
            X,y=pos[-1]; print(d,P['s'],P['lv'],'wind',round(a),round(b),'idle s',idle,'tank',(round(X),round(y)),'next',nx[4]['name'],(round(nx[4]['x']),round(nx[4]['y'])),'yd',round(math.dist((X,y),(nx[4]['x'],nx[4]['y']))),'engaged after calm',round(nx[0]-b,1))
