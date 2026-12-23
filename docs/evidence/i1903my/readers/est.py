# the loss in k/s: seconds of gap at bosses a rogue stood swinging with 80+ energy, times its boss damage per cast second; upper and lower estimate
import pickle
tot=C=0
for s in('aa','ac','ab','bb'):
    P=pickle.load(open(f'p/{s}.pkl','rb')); g=[k for k,v in P['mem'].items() if v=='Subtlety'][0]
    E=[e for e in P['ev'] if e[1]==g]
    cs=[(e[0]-e[4].get('read_ms',0)/1000,e[4]['spell'],e[4]['power_before']) for e in E if e[2:4]==('rotation','cast_verified')]
    w=[e[0] for e in E if e[2:4]==('damage','white')]
    for en in P['enc']:
        if not en[2]: continue
        L=en[2]-en[1]; gp=[(a+1,b) for (a,x,_),(b,y,p) in zip(cs,cs[1:]) if en[1]<=a<=en[2] and 3.5<b-a<25 and p>=80 and sum(a+1<t<b for t in w)/(b-a-1)>1]
        GS=sum(b-a for a,b in gp); D=[(e[0],e[4]['amount']) for e in E if e[2:4]==('damage','done') and en[1]<=e[0]<=en[2]]
        din=sum(x for t,x in D if any(a<=t<=b for a,b in gp)); dall=sum(x for t,x in D)
        bs=sorted(e[4]['amount'] for e in E if e[2:4]==('damage','done') and e[4]['spell']==53); m=bs[len(bs)//2]
        print(s,en[0][:9],round(L),'k/s',round(dall/L/1000),'gap %',round(100*GS/L),'in gap k/s',round(din/max(GS,1)/1000),'outside',round((dall-din)/(L-GS)/1000),'| estimate if gaps ran at the outside rate +',round(GS/L*((dall-din)/(L-GS)-din/max(GS,1))/1000),'| at Backstab alone +',round(GS*m/L/1000))
