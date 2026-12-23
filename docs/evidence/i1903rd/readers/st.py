import pickle,sys,collections as C
R={'qr':{'aa':(936,1143),'ab':(802,1072),'ac':(800,1004),'ad':(801,1004)},'qz':{'aa':(759,1052),'ab':(812,1087),'ac':(839,1078),'ad':(888,1107)}}
for d in R:
  tot=C.Counter()
  for k,(a,b) in R[d].items():
    P=pickle.load(open(f"s_{d}_{k}.pkl","rb")); cur='start'; t0=a; c=C.Counter(); wind=0;wt=None
    for t,g,f,y,p,x,z in P['ev']:
        if not a<=t<=b: continue
        n=None
        if f=='pull' and y=='leftover':
            r=p.get('result')
            if r=='refused': n=p['why'].split(',')[0]; n=(n.split(':')[1] if ':' in n else n); 
            elif r in('overlap','walk_on'): n='DRAW'
            elif r=='not_asked': n='DRAW'
        elif f=='pull' and y=='pull' and p.get('result')=='pulling': n='DRAW'
        elif f=='pull' and y=='chain' and p.get('result') in('gathered','tank_health'): n='gathered'
        if n: c[cur]+=t-t0; cur=n; t0=t
        if f=='shelter' and y=='phase':
            if p.get('phase')=='warning' and wt is None: wt=t
            if p.get('phase') in('calm','off') and wt and p.get('result')!='seek': wind+=t-wt; wt=None
    c[cur]+=b-t0; tot.update(c); print(d,k,round(b-a),'warning+wind',round(wind),{q:round(v) for q,v in c.most_common()})
  print(d,'mean',{q:round(v/4) for q,v in tot.most_common()})
