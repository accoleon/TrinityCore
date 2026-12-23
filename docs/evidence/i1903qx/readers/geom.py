"""geom.py: in every gather, the moves of the puller after a draw that the new way check looks at: the recorded place where an outsider noticed the puller, and its distance."""
import pickle,json,math
R='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p/'
W={11000593:(4249,-5166,'Spirit'),11000579:(4216.6,-5143,'Striker'),11000580:(4214.2,-5146,'Striker')}
for k in 'aa ab ac ad ba bb bc bd'.split():
    P=pickle.load(open(R+k+'.pkl','rb')); T=[g for g,x in P['mem'].items() if x=='Blood'][0]
    ev=[e for e in P['ev'] if e[1]==T]
    for e in ev:
        if e[2]=='steer' and e[3]=='leg' and e[4].get('caller') in('chase','pull_secure') and e[5]:
            d=e[4]; a=(e[5],e[6]); b=(d['dst_x'],d['dst_y']); L=math.dist(a,b)
            if L<8: continue
            for sp,(x,y,n) in W.items():
                u=max(0,min(1,((x-a[0])*(b[0]-a[0])+(y-a[1])*(b[1]-a[1]))/L/L)); m=math.dist((x,y),(a[0]+u*(b[0]-a[0]),a[1]+u*(b[1]-a[1])))
                if m<19: print(k,round(e[0],1),d['caller'],'from',tuple(map(round,a)),'to',tuple(map(round,b)),n,'start %.1f nearest %.1f yd'%(math.dist(a,(x,y)),m))
