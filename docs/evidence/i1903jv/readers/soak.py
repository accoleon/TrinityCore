from lib import *
import sys,statistics as st
for db in sys.argv[1:] or ('r10.sqlite','r11.sqlite'):
    AG=collections.Counter(); np=0
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        s=next(iter(nm.values()))[0][-2:]; np+=1
        T=list(ev(c,R,nm,a,b+500,"feature='damage' and type='taken'"))
        ap=collections.Counter(); app=[]
        for t,g,ty,d in ev(c,R,nm,a,b,"feature='metrics' and type='aura'"):
            if d['spell']==1234846: ap[nm[g][0][:4],d['what']]+=1
        disp=collections.Counter()
        for t,g,ty,d in ev(c,R,nm,a,b,"feature='dispel' and type='applied'"):
            if d['aura']==1234846: disp[d['target'][:4]]+=1
        tk=collections.Counter(nm[g][0][:4] for t,g,ty,d in T if d['spell']==1234846)
        sz=[round(d['original']/1e3) for t,g,ty,d in T if d['spell']==1234846 and nm[g][0][:4]=='Kuko']
        first=min([t for t,g,ty,d in T if d.get('killed')],default=b)
        bu=sorted({round((t-a)/1000) for t,g,ty,d in T if d['spell']==1245593})
        pot=[(nm[g][0][:4],round((t-a)/1000,1),d.get('item') or d.get('spell')) for t,g,ty,d in ev(c,R,nm,a,b,"feature='consumable' and type='used'")]
        soak=collections.Counter(nm[g][0][:4] for t,g,ty,d in ev(c,R,nm,a,b,"feature='encounter' and type='soak'") if d.get('role')=='soaker' and d.get('spell')==1234740)
        AG.update({('ap',k):v for k,v in disp.items()}); AG.update({('tick',k):v for k,v in tk.items()}); AG.update({('ord',k):v for k,v in soak.items()})
        print(s,res,'applied',dict(disp),'ticks',dict(tk),'ordered',dict(soak),'bursts',bu,'healer tick k',(min(sz),round(st.median(sz)),max(sz)) if sz else '','\n     used',pot)
    print(db,np,{k:round(v/np,1) for k,v in sorted(AG.items())})
