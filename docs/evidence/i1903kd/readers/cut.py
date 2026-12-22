"""cut.py DIR DB:RUN OUT SUFFIX..: each party's first Nanea fight, dealers' rows, pickled"""
import sys,pickle
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
import json as J
out=sys.argv.pop(2); res={}
for s in sys.argv[2:]:
    P=party(s)
    if not P: print(s,'none'); continue
    if not P['na']: P['end']+=300e3
    Q=[((t-P['T'])/1000,P['M'][g],f,ty,J.loads(p),x,y) for t,g,f,ty,p,x,y in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({P['q']}) and t between ? and ? and feature in ('damage','rotation','cooldown','metrics','death','trinket','consumable','target','spacing','encounter','facing','controller','timeline','timing') order by t,id",(r,P['T'],P['end']+1000))]
    z=[t for t,m,f,ty,d,x,y in Q if f=='damage' and d.get('target_entry')==244889 and ty in('done','white')]
    if not z: print(s,'no fight'); continue
    a=z[0]; b=a
    for t in z:
        if t-b>25: break
        b=t
    # she is beaten at 1 health, not killed: bleeds go on striking her; the fight ends as the damage reaches her 65.197 million health
    h=0
    for t,m,f,ty,d,x,y in Q:
        if f=='damage' and ty in('done','pet_done') and d.get('target_entry')==244889 and a<=t<=b:
            h+=d['amount']
            if h>=float(os.environ.get('HP','65197204')): b=t; break
    res[s]=dict(a=a,b=b,lv=P['lv'],rows=[(t-a,)+tuple(rest) for t,*rest in Q if a-25<=t<=b+3])
    print(s,P['lv'],round(a),round(b),len(res[s]['rows']))
pickle.dump(res,open(out,'wb'))
