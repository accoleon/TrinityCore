import pickle,sys
from collections import defaultdict,Counter
SP={250:'Blood',65:'Holy',71:'Arms',262:'Ele',261:'Sub'}
P=[p for p in pickle.load(open(sys.argv[1]+'.pkl','rb')) if p['enc']==3209]
print(P[0]['taken'][0])
from collections import Counter
for p in P[:8]:
    hits=[(t-p['a'],SP[p['pl'][g][0]],d) for t,g,d,x,y in p['taken'] if d['spell']==int(sys.argv[2]) and d['original']]
    groups=[]
    for h in hits:
        if not groups or h[0]-groups[-1][-1][0]>20000: groups.append([])
        groups[-1].append(h)
    print(p['inst'],p['res'],round((p['b']-p['a'])/1000),[(round(g[0][0]/1000),round((g[-1][0]-g[0][0])/1000,1),len(g),dict(Counter(h[1] for h in g))) for g in groups])
