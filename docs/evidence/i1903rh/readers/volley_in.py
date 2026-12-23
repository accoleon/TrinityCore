# volley_in.py: norm.pkl (the recorded +24 pulls) as the input of volley.cpp: per volley its bellow, the circles, each member's start health and later health changes without Toxic Spores.
import pickle,collections,statistics as st
from norm import SP,TH,bell
from plan import role
# the healer's heals of one member, which go to the lowest one in the replay
DIRECT={19750,82326,85673,25914,20473,156322,183998,223306,275773,1229746}
M=['Blood','Holy','Elem','Arms','Subt']; CD={4987:8,20594:120,65116:120,383013:120,48707:40}
for q in pickle.load(open('norm.pkl','rb')):
    if q['src']!='ours': continue
    B=bell(q); raw=q['raw']['ev']; mx=q['mx']; ds={}
    for t,n,fe,ty,d in raw:
        if fe=='rotation' and ty in('cast_verified','external_cast') and d.get('spell')==6940: ds[round(t)]=(t,role(d.get('target')))
    ams=[c['t'] for c in q['cast'] if c['s']==48707]
    print('pull',q['id'].replace(' ','_'))
    for i,b in enumerate(B):
        a=b-18.3
        if not i: continue
        soak=[1 for t,n,fe,ty,d in raw if (fe,ty)==('controller','order') and d.get('kind')=='soak' and d['state']=='landed' and a<t<=b+1]
        # the circles that fell: 6, or 12 with the Mushroom Pile's bonus (some of them were stood in by the tank with no order)
        thr=sorted(e['t'] for e in q['taken'] if e['s']==TH and a<e['t']<b)
        if not thr or len(soak)<2: continue
        print('volley',i+1,round(b*1000),12 if len(soak)>7 else 6,len(soak),round((thr[-1]-b)*1000))
        for t,m in ds.values():
            if a<t<=b+.2 and m in M: print('sac',round((t-b)*1000),M.index(m))
        for t in ams:
            if a-7<t<b: print('ams',round((t-b)*1000))
        for k,m in enumerate(M):
            ev=[]
            for e in q['taken']:
                if e['m']==m and a-6<e['t']<b-.02: ev.append((e['t'],-(e['dmg']+e['over'])/e['mx']*100,e['s']==SP,(e['hp'],e['mx'])))
            for h in q['heal']:
                if h['m']==m and a-6<h['t']<b-.02: ev.append((h['t'],(h['amt']+h['over'])/(h['mx'] or mx[m])*100,2 if m!='Blood' and h['by']=='Holy' and not h['tick'] and h['s'] in DIRECT else False,(h['hp'],h['mx'])))
            ev.sort(key=lambda x:x[0])
            before=[e for e in ev if e[0]<a]; after=[e for e in ev if e[0]>=a]
            start=100*before[-1][3][0]/before[-1][3][1] if before and before[-1][3][1] else 100.
            dead=any(t<b-.05 and t>(B[i-1]) and mm==m for t,mm in q['death']) or any(t<=B[i-1] and mm==m for t,mm in q['death'])
            hit=[d['hit_loss_pct'] for t,n,fe,ty,d in raw if (fe,ty)==('controller','order') and d.get('kind')=='soak' and a<t<b and role(d['bot'])==m and d['hit_loss_pct']>1]
            last=[e for e in ev if e[3][1]]
            rec=100*last[-1][3][0]/last[-1][3][1] if last else 100.
            heal=sum(e[1] for e in after if e[1]>0)/18.3
            print('member',k,round(start,1),int(dead),round(st.median(hit),1) if hit else (90 if m=='Blood' else 120),round(heal,2),round(rec,1),round(sum(-e[1] for e in after if e[2]),1))
            print('ev',*[f"{round((e[0]-b)*1000)}:{e[1]:.2f}:{int(e[2])}" for e in after])
