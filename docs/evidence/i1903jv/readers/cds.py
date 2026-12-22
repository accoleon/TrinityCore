from lib import *
import sys
W={98008:'SLT',108280:'HTT',97462:'Rally',108271:'Astral',22812:'Bark',61336:'SI',5487:'Bear',22842:'FR',118038:'DbtS',386208:'DefSt',1966:'Feint',31224:'Cloak',5277:'Evas',185311:'CVial',23920:'Refl',2825:'Lust',79206:'SG',16191:'MTT'}
for db in sys.argv[1:] or ('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        s=next(iter(nm.values()))[0][-2:]; o=collections.defaultdict(list)
        for t,g,ty,d in ev(c,R,nm,a-2000,b,"(feature='rotation' and type in('cast_verified','cast_unverified')) or (feature='cooldown' and type='cast')"):
            if d.get('spell') in W:
                L=o[nm[g][0][:4],W[d['spell']]]; x=round((t-a)/1000)
                if not L or x-L[-1]>1: L.append(x)
        print(s,res,round((b-a)/1000)); 
        for m in('Kuko','Tufl','Tret','Saed'): print('   ',m,{k[1]:v for k,v in o.items() if k[0]==m})
