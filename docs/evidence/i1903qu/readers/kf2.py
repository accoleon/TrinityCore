from plib import *
L=lib('01f81c805f2','base'); S1=dict(SEED); S1[250478]=(104463,480000,1e9)
def tg(lv,c,seed=None): return [T(lv,ENT[x],0.,0.,None,i+1,seed) for i,n in enumerate(c) for x in ROUTE['blood'][n]]
dc=lambda r:r['tank']+r['oth']
add=lambda j,*p:1-math.exp(-max(0,dc(j)-sum(map(dc,p))))
for h in (0,.30,.35):
  print('heal row',h or 'as learned')
  for s in ('aa','ab','ac','ad','ba','bb','bc'):
    lv=F['LV'][s]; d=[d for t,d in F['DEC'][s] if d['route_pulls'][:2] in('25','27')][0]; d=dict(d,party_heal=max(d['party_heal'],h*F['MH'][s,'Holy']))
    f=lambda c,dr,sd=None,p=s,**k:project(L,p,d,tg(lv,c,sd),dr,burst=0.,**k)
    a,sq,j,j1=f((25,26,27),18),f((28,),4),f((25,26,27,28),20),f((25,26,27,28),20,S1); w=f((32,),4);x=f((33,),4);y=f((32,33),6)
    print(s,lv,f"25-27 {a['x']:.2f} {a['kill']:.0f}s | 28 {sq['x']:.2f} {sq['kill']:.0f}s | all {j['x']:.2f} added {add(j,a,sq):.2f} {j['kill']:.0f}s | squall first {j1['x']:.2f} added {add(j1,a,sq):.2f} {j1['kill']:.0f}s || 32 {w['x']:.2f} {w['kill']:.0f}s | 33 {x['x']:.2f} {x['kill']:.0f}s | both {y['x']:.2f} tank {1-math.exp(-y['tank']):.2f} added {add(y,w,x):.2f} {y['kill']:.0f}s")
