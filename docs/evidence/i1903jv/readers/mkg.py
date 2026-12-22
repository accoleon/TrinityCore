# the recorded Hoardmonger pulls as input of the replay: hoard.pkl
from lib import *
import pickle,statistics as st
OUT=[]
BASE={'Viad':1465e3,'Kuko':1146e3,'Tufl':1041e3,'Tret':1099e3,'Saed':1050e3}
ROLE={'Viad':'t','Kuko':'h','Tufl':'d','Tret':'d','Saed':'d'}
for db in('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        sfx=next(iter(nm.values()))[0][-2:]; K=[g for g,n in nm.items() if n[0].startswith('Kuko')][0]; by={n[0]:n[0][:4] for n in nm.values()}
        T=list(ev(c,R,nm,a,b,"feature='damage' and type='taken'")); H=list(ev(c,R,nm,a,b,"feature='heal' and type='done'"))
        dead=[(t-a)/1000 for t,g,ty,d in T if d.get('killed')]; first=min(dead,default=(b-a)/1000)
        n=int(first)+ (0 if dead else 0)
        loss={m:[] for m in BASE}; other={m:[] for m in BASE}
        for t,g,ty,d in T:
            m=nm[g][0][:4]; s=(t-a)/1000
            if s<=first+.01 and d.get('max_hp') and d['health_removed']>0: loss[m].append((s,d['health_removed']/d['max_hp']*BASE[m]+(d.get('overkill',0)/d['max_hp']*BASE[m] if d.get('killed') else 0),d['spell']))
        for t,g,ty,d in H:
            if d['target'] in by and g!=K and (t-a)/1000<=first: m=by[d['target']]; other[m].append(((t-a)/1000,d['amount']/d['target_max_hp']*BASE[m],nm[g][0][:4]==m))
            # the healer's leech, health potion, runes and passive heals stay as recorded
            elif d['target'] in by and g==K and d['spell'] in(1295247,31616,143924,294020,1287665,462384,1268685): m=by[d['target']]; other[m].append(((t-a)/1000,d['amount']/d['target_max_hp']*BASE[m],m=='Kuko'))
        cs=[((t-a)/1000,d['spell']) for t,g,ty,d in ev(c,R,nm,a,b,"feature='rotation' and type in('cast_verified','cast_unverified')") if g==K]
        cds=[]
        for t,s in cs:
            if s in(108280,98008) and t<first and not any(x[1]==s and t-x[0]<30 for x in cds): cds.append((t,s))
        ph=[]
        for t,g,ty,d in T:
            if d['spell'] in(1234681,1235125) and d['kind']=='spell' and (not ph or (t-a)/1000-ph[-1][0]>15): ph.append(((t-a)/1000,75))
        disp=[(t-a)/1000 for t,s in ((t,d['spell']) for t,g,ty,d in ev(c,R,nm,a,b,"feature='rotation' and type='dispel_cast'") if g==K)]
        m0=[d['power_before'] for t,g,ty,d in ev(c,R,nm,a-3000,b,"feature='rotation' and type='cast_verified'") if g==K and d.get('power_before',0)>1000]
        mv=[]
        L=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='encounter' and type='walk'") if g==K]
        for t,d in L: mv.append(((t-a)/1000-d.get('walk_s',0),(t-a)/1000))
        for m in loss: loss[m].sort(); other[m].sort()
        OUT.append(dict(name=f'{db[:3]} {sfx} {res}',role=dict(ROLE),h='Kuko',max=dict(BASE),loss={m:[(x[0],x[1]) for x in v] for m,v in loss.items()},lossid=loss,other=other,draw=0,phit=ph,alive=[1]*400,dispels=sorted(disp),walk=0,n=n,t0=0,cds=cds,mana0=m0[0] if m0 else 27e4,walks=mv,res=res,casts=[x for x in cs if x[0]<first]))
        print(OUT[-1]['name'],n,'cds',[(round(x),y) for x,y in cds],'dispels',len(disp),'walk s',round(sum(y-x for x,y in mv)),'walks',len(mv))
pickle.dump(OUT,open('hoard.pkl','wb'))
