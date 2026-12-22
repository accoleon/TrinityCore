from lib import *
exec(open('gate.py').read().split('def scan')[0].split('"""',2)[2])
runs=C.defaultdict(list)
for k in store:
    M,loss,hp,press,inc,dead,lv,reas=store[k]
    np=sum(1 for a,*_ in press if a<=300)
    sev=rdy=res=eff=0;ev=[]
    for i in range(0,600):
        u=i/2;l,low,dy,ic=at(store,k,u)
        if not(l>=300 and low<=40):continue
        sev+=.5
        h=[g for g in M if M[g]=='Resto'][0]
        if any(M[g]=='Resto' and a<=u<a+60 for a,g in dead):continue
        own=max([a for a,g,q,_,_ in press if g==h and a<u] or [-999]); o=max([a for a,g,q,_,_ in press if a<u] or [-999])
        r=[CD[sp][0] for sp in (108280,98008) if not [a for a,_,q,_,_ in press if q==sp and u-CD[sp][1]<a<u]]
        if r:
            rdy+=.5
            if u-own<45 and dy<2:res+=.5
            if u-o<10:eff+=.5
    first=sorted(a for a,*_ in press)[:3]
    runs[k[0],lv].append((np,sev,rdy,res,eff));print(k,'presses to 300 s',np,'severe s %.1f, ready %.1f of them, held by reserve %.1f, by an effect under 10 s %.1f'%(sev,rdy,res,eff))
for a,v in runs.items():print(a,'median presses %.1f'%st.median(x[0] for x in v),'sums',[sum(x[i] for x in v) for i in range(1,5)])
