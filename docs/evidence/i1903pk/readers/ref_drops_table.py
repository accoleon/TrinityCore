"""The logged groups' drops by wave: positions, spacing, walk of the pack; and ours beside them."""
import json, math, collections, statistics as st
S='/home/accoleon/wowmidnight-runtime/scratch/'
ref=json.load(open(S+'i1903pk-refdrops.json')); ours=json.load(open(S+'i1903pk-echoes.json'))
FL=json.load(open(S+'i1903pk-floor.json'))
d=lambda a,b: math.hypot(a[0]-b[0],a[1]-b[1])
def waves(drops):   # [(t s, x, y)] -> waves by time
    w=[]
    for t,x,y in sorted(drops):
        if w and t-w[-1][0][0]<5: w[-1].append((t,x,y))
        else: w.append([(t,x,y)])
    return w
def living(w,k):
    """Echoes standing as wave k lands: 2 waves a cycle, an Echo goes with the second Fury after it: the cycle before's and this one's"""
    c=k//2; return [p for j in range(max(0,2*(c-1)),k) for p in w[j]]
def measure(name,drops,boss=None,show=False):
    w=waves(drops)
    same=[];old=[];wide=[];rad=[];free=[]
    for k,v in enumerate(w):
        P=[(x,y) for t,x,y in v]; L=[(x,y) for t,x,y in living(w,k)]
        for i,a in enumerate(P):
            o=[d(a,b) for j,b in enumerate(P) if j!=i]
            if o: same.append(min(o))
            if L: old.append(min(d(a,b) for b in L))
        if len(P)>1: wide.append(max(d(a,b) for a in P for b in P))
        allp=P+L; free.append(sum(all(math.hypot(x-a[0],y-a[1])>8 for a in allp) for x,y in FL)/len(FL))
    print('%-14s waves %d drops %d | nearest same wave med %.1f min %.1f | nearest standing med %.1f min %.1f | widest pair a wave %s | free floor %% %s'%(name,len(w),len(drops),st.median(same or [0]),min(same or [0]),st.median(old or [0]),min(old or [0]),' '.join('%.0f'%x for x in wide),' '.join('%.0f'%(100*x) for x in free)))
    if show:
        for k,v in enumerate(w): print('    wave',k+1,'+%.0f s'%v[0][0],' '.join('(%.0f,%.0f)'%(x,y) for t,x,y in v))
    return same,old,free
R=[]
for run,o in ref.items():
    h=[(t,y,-x) for t,b,g,x,y,ra in o['hits'] if b and x]   # a log's x is the world's -y, its y the world's x
    if len(h)<12: continue
    t0=h[0][0]; h=[(t-t0,x,y) for t,x,y in h]
    R.append(measure(run,h,show=run in('26968381','22980036')))
print('stops by spec a run',{r:dict(collections.Counter(s for t,g,s in o['fury'])) for r,o in ref.items() if len(o['fury'])>=10})
O=[]
for i,p in ours.items():
    if p['drops']:
        t0=p['mauls'][0]['t']; O.append(measure('ours '+i,[((a[0]-t0)/1000,a[2],a[3]) for a in p['drops']]))
for n,X in (('logs',R),('ours',O)):
    print(n,'same wave med %.1f, nearest standing med %.1f, free share at waves 1..6: %s'%(st.median([y for x in X for y in x[0]]),st.median([y for x in X for y in x[1]]),' '.join('%.0f'%(100*st.median([x[2][k] for x in X if len(x[2])>k])) for k in range(6))))
