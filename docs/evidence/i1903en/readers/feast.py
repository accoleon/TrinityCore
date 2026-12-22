"""The 62 member-casts of a Feast of Misery the healer did not reach (c62.py): what the two rules change. A healer refused at the pyre before the Feast is taken to be
through it 4 s after the refused hop began and to run its logged 7 yd/s straight at the party's fight."""
import pickle,json,math,collections,sec
S=pickle.load(open('state.pkl','rb')); PP={}
for s in('dd','df','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')): PP[(s,P['run'],P['suf'])]=P
FAR=(4349.8,-4951.1)
def reach(z): return (z['dist'] or 0)<=40 and any(-6.9<=c[0]<0 for c in z['casts'])
c=collections.Counter(); g=collections.Counter()
for z in S:
    if reach(z): continue
    P=PP[(z['set'],z['run'],z['party'])]; t0=z['t0']; m={'Druid':'feral','Warrior':'arms','Rogue':'outlaw'}[z['cls']]; hd=z['healerdead'] or 0
    R=[t-45000 for t,ro,f,ty,pl in P['ev'] if ro=='healer' and f=='navlink' and ty=='cross' and '"timed_out"' in pl and t-45000>hd]
    crossed=[t for t,ro,f,ty,pl in P['ev'] if ro=='healer' and f=='navlink' and ty=='cross' and '"crossed"' in pl and hd<t<t0]
    R=[h for h in R if h<t0 and not any(h<x for x in crossed)]
    if 40<(z['dist'] or 0)<=60: k='40-60 yd: the kept distance'
    elif R:
        v=sec.interp(P['pos'][m],t0); need=4+max(0,math.dist(v[:2],FAR)-40)/7; k='refused at the pyre before it: within 40 yd in time' if (t0-min(R))/1000-6.9>=need else 'refused at the pyre before it: too late'
    elif z['healerdead'] and not any(t>hd+1500 for t,ro,f,ty,pl in P['ev'] if ro=='healer' and f=='rotation' and ty.startswith('cast_') and t<t0): k='lies dead'
    else: k='runs back, not refused'
    c[k]+=1; g[k]+=bool(z['logged'] and not z['saved'])
for k,n in c.most_common(): print(f'{n:3d} member-casts, {g[k]:2d} of the 16 deaths: {k}')
