import pickle,collections
X=pickle.load(open('norm.pkl','rb'))
from plan import role
for q in X:
    if q['src']=='log': continue
    ams=[t for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('rotation','cast_verified') and d['spell']==48707]
    so=[t for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('controller','order') and d.get('kind')=='soak' and d['state']=='landed' and role(d['bot'])=='Blood']
    for t in so:
        if any(a+.1<t<a+5 for a in ams):
            ap=[x for x in q['A'] if x[1]=='Blood' and abs(x[0]-t)<.1]; tk=[(round(e['t'],1),e['orig']) for e in q['taken'] if e['m']=='Blood' and e['s']==1234846 and t-.1<e['t']<t+2.2]
            print(q['id'],round(t,2),'in AMS from',[round(a,1) for a in ams if a<t<a+5],'applied',ap,'ticks',tk)
