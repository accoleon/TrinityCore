"""posi.py PKL FROM TO STEP: positions and health of the members and of each creature in the fight, every STEP seconds of the stretch."""
import pickle,sys,bisect
d=pickle.load(open(sys.argv[1],'rb')); a=d['a']; lo,hi,st=map(float,sys.argv[2:5])
def at(q,t):
    i=bisect.bisect_right([x[0] for x in q],t)-1; return q[i] if i>=0 and t-q[i][0]<6 else None
sw=(lambda x,y:(x,y)) if d['side']=='ours' else (lambda x,y:(y,-x))
t=lo
while t<=hi:
    o=[]
    for m,q in sorted(d['pos'].items()):
        p=at(q,t+a); 
        if p: x,y=sw(p[1],p[2]); o.append(f"{m[:5]} {x:.0f},{y:.0f} {100*p[3]/p[4]:.0f}%")
    c=[]
    for k,x in d['cr'].items():
        if x['first']<=t+a<=(x['dead'] or x['last']) and x['life']:
            p=at(x['life'],t+a)
            if p: X,Y=sw(p[2],p[3]); c.append(f"{x['name'][:4]}{x['name'].split()[-1][:4]} {X:.0f},{Y:.0f} {100*p[1]/(x['maxhp'] or 1):.0f}%")
    print(f"{t:5.0f} | {' | '.join(o)}\n        {' ; '.join(c)}"); t+=st
