"""The tank's hits as a percent of the creature's maximum health (threat = damage x 10.5; health = all damage the party did to a creature that died)."""
import pickle,glob,collections as C
R=C.defaultdict(list); W=[]
for f in sorted(glob.glob('pk/*/*.pkl')):
    P=pickle.load(open(f,'rb')); m=P['mem']; T=[g for g in m if m[g]=='Blood']
    if not T: continue
    hp=C.Counter(); dead=set(); hits=[]
    for e in P['ev']:
        if (e[2],e[3])==('damage','done'):
            p=e[4]; g=p['target_guid']; hp[g]+=p['amount']
            if p['killed']: dead.add(g)
            if e[1]==T[0]: hits.append((e[0],g,p.get('spell'),p['amount']))
    acc=C.Counter(); first={}; ok={}
    for t,g,s,a in hits:
        if g not in dead: continue
        x=1050*a/hp[g]; R[s].append(x); acc[g]+=x; first.setdefault(g,t)
        if acc[g]>=.5: ok.setdefault(g,t)
    W+=[ok.get(g,first[g]+99)-first[g] for g in first]
for s,v in sorted(R.items(),key=lambda x:-len(x[1]))[:14]:
    v.sort(); n=len(v); print(s,n,'pct q10/50/90',*[round(v[int(n*q)],2) for q in(.1,.5,.9)],'share under .5',round(sum(x<.5 for x in v)/n,2))
W.sort(); n=len(W); print('seconds from the first hit to 0.5 percent, q50/75/90/95',*[round(W[int(n*q)],2) for q in(.5,.75,.9,.95)],n)
