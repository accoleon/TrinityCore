from split import *
import statistics as st
ref=refside("24460440",hi=900); new=pickle.load(open("/tmp/ng/new.pk","rb"))
def W(o): return next(a for a,s in o['members'].items() if s=="Warlock-Demonology")
sides=[('log',ref)]+[(o['label'],o) for o in new if 'Warlock-Demonology' in o['members'].values() and o['label'] in('ac','ai','af')]
m=W(ref); print('SP',Counter((x[4],x[5]) for x in ref['casts'] if x[1]==m and 40<x[0]<110).most_common(8))
for lab,o in sides:
    m=W(o); H=[h for h in o['hits'] if h[1]==m]
    for n in ('Burning Cleave','Mind Sear','Shadow Nova'):
        g=[]
        for h in H:
            if nm(h[2],ref['names'])!=n: continue
            if g and h[0]-g[-1][0]<0.15: g[-1][1].append(h)
            else: g.append((h[0],[h]))
        print(lab,n)
        for t,hs in g[:46 if n=='Burning Cleave' and lab=='log' else 16]:
            nc=sorted([h[3] for h in hs if not h[6]],reverse=True)
            print('  %6.1f n=%2d nc max %6.1f med %6.1f | '%(t,len(hs),nc[0]/1e3 if nc else 0,st.median(nc)/1e3 if nc else 0),[round(x/1e3) for x in nc][:12])
