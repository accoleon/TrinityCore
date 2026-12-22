import sqlite3,json,collections,bisect
S='/home/accoleon/wowmidnight-runtime/evidence/i1903ei/scratch/'
o=json.load(open(S+'ref-Rq8vjW6TXLaMwYPA.json')); T=o['tank'][0]
B=sorted([(e['timestamp'],e['type'],e.get('stack')) for e in o['bf'] if e['abilityGameID']==195630 and e['targetID']==T])
st=0; tl=[]
adds=0
for t,ty,k in B:
    if ty=='applybuff': st=1; adds+=1
    elif ty=='applybuffstack': adds+=(k or st+1)-st; st=k or st+1
    elif ty in('removebuff',): st=0
    elif ty=='removebuffstack': st=k or 0
    tl.append((t,st))
ts=[t for t,_ in tl]
print('ref events',collections.Counter(b[1] for b in B),'stacks gained',adds)
def at(t):
    i=bisect.bisect_left(ts,t)-1
    return tl[i][1] if i>=0 else 0
g=collections.defaultdict(collections.Counter)
sw=[d for d in o['dt'] if d['abilityGameID']==1]
for d in sw: g[at(d['timestamp'])][d['hitType']]+=1
tot=collections.Counter()
for k,v in sorted(g.items()): n=sum(v.values()); print('stacks',k,n,'dodge %.0f%%'%(100*v[7]/n))
adds_t=collections.Counter()
cs=[(c['timestamp'],o['ab'][str(c['abilityGameID'])][0]) for c in o['cs'] if c['type']=='cast' and c['sourceID']==T]
ev=[]
for d in o['dt']:
    if d['abilityGameID']!=124255: ev.append((d['timestamp'],('swing' if d['abilityGameID']==1 else o['ab'][str(d['abilityGameID'])][0])+':'+str(d['hitType'])))
evs=sorted(ev)
prev=0
for (t,s),(tt,ty,k) in zip(tl,B):
    if s>prev:
        near=sorted(set([n for x,n in cs if 0<=t-x<=60]+[n for x,n in evs if abs(t-x)<=15]))
        for n in near or ['?']: adds_t[n]+=1.0/len(near or [1])
    prev=s
print({k:round(v) for k,v in adds_t.most_common(16)})
print('landed swings',sum(d['hitType'] in(1,2,4) for d in sw),'mastery sheet 818')
