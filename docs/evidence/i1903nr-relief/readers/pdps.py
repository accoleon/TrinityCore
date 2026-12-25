"""Party damage a second and seconds of the pack alive: median over keys of the damage of the first 60 s of the stand, by set and route; the seconds a member stood over 20 yd from the tank and under 100 k/s."""
import pickle,sys,statistics as st
from split import stack0
for b in sys.argv[1:]:
    O=pickle.load(open(b+'.pk','rb')); R={}
    for o in O:
        a=stack0(o['hits'],8) 
        if a is None: a=stack0(o['hits'],6)
        k=tuple(sorted(o['members'].values())); R.setdefault(k,[]).append((o['label'],a,sum(h[3] for h in o['hits'] if a<=h[0]<a+60)/6e4))
    print(b); [print('  ',' '.join(x.split('-')[1][:8] for x in k),'median %.0f k/s'%st.median(x[2] for x in v),[(l,a,round(d)) for l,a,d in v]) for k,v in R.items()]
