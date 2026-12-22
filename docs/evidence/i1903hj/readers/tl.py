"""tl.py PKL SPEC SIDE,...  : each press in order, seconds from the stand, with the creatures the party struck in the last 3 s (n) and the creatures that cast's own hits found"""
import sys,pickle,collections as Co
S=pickle.load(open(sys.argv[1],'rb')); spec=sys.argv[2]; N=S['ref']['names']
AB={'Mortal Strike':'MS','Cleave':'Clv','Overpower':'OP','Execute':'Exe','Bladestorm':'BLADESTORM','Avatar':'AVATAR','Colossus Smash':'CSMASH','Slam':'Slam','Heroic Strike':'HS','Pistol Shot':'PS','Sinister Strike':'SS','Between the Eyes':'BtE','Dispatch':'Dis','Blade Flurry':'BF','Blade Rush':'BRUSH','Killing Spree':'KSPREE','Adrenaline Rush':'ADRUSH','Roll the Bones':'RTB','Coup de Grace':'CdG'}
for side in (sys.argv[3].split(',') if len(sys.argv)>3 else S):
    s=S[side]; g=[k for k,v in s['who'].items() if v==spec][0]; h=Co.defaultdict(set)
    for r in s['D']: h[int(r[0]*2)].add(r[3])
    print('##',side); row=[];sec=None;last={}
    for t,p,sp,tg,d in sorted(s['C'],key=lambda x:x[0]):
        if p!=g or t<-20 or t>40: continue
        n=N.get(sp,str(sp))
        if t-last.get(n,-9)<.3: continue
        last[n]=t
        live=set().union(*[h[i] for i in range(int(t*2)-4,int(t*2)+5)]); 
        mine={r[3] for r in s['D'] if r[1]==g and t-.1<=r[0]<=t+.8 and r[2]==sp}
        q=int(t//5)*5
        if q!=sec: row.append('\n %+3d [%d]'%(q,len(live))); sec=q
        row.append('%s%s'%(AB.get(n,n),'/%d'%len(mine) if len(mine)>1 else ''))
    print(' '.join(row))
