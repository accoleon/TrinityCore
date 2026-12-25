import sys; sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903oh/work')
from d import *
a,b=20,100
def casts(k,g,a,b):
    """own casts: verified, unverified, orders fired"""
    out=[]
    for e in ev(k,['cast_verified','cast_unverified'],a,b,g,'rotation'): out.append((e[0]-(e[5].get('read_ms') or 0)/1000,e[5]['spell']))
    for e in ev(k,['order'],a,b,g,'controller'):
        if e[5]['state']=='fired' and e[5]['kind']=='guard' and e[5]['spell']: out.append((e[0],e[5]['spell']))
    return sorted(out)
if __name__=='__main__':
    for k in keys():
        tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
        x=casts(k,tank,0,130)
        for n,s in (('KS',121253),('BoF',115181),('CI',1241059),('SHS',116705),('NIU',132578),('FORT',115203),('SWEEP',119381),('PARA',115078),('BOB',115399)):
            t=[round(q[0]) for q in x if q[1]==s]; print(k['name'],n,len(t),t)
        deaths=[(round(e[0],1),k['M'][e[1]][0]) for e in ev(k,['death','died','fall'],0,200) if e[1] in k['M']]
        print(deaths)
