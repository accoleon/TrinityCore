# Every Onslaught (three 1297793 hits) on every member: what a projection made at the first hit gives with r percent of maximum health healed a second between the
# hits, against what happened. Damage is the recorded hit after reductions ('original') and the absorbs standing at the first hit.
import sys, collections as C, statistics as st; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
OWN={498,642,1966,5277,31224,118038,108271,48792,49028,55233}
R=[]
for d in ('/tmp/rc/pz','/tmp/rc/pr'):
    for P in mj.load(d):
        for x in [x for x in P["enc"] if x[0]=="Nalorakk"]:
            for g,s in P['mem'].items():
                hits=[(e[0],e[4]) for e in P['ev'] if x[1]<e[0]<=x[2]+1 and e[1]==g and e[2:4]==('damage','taken') and e[4]['spell']==1297793]
                i=0
                while i<len(hits):
                    grp=[h for h in hits if 0<=h[0]-hits[i][0]<2.6]; i+=len(grp)
                    m=grp[0][1]['max_hp']; a=grp[0][1]; start=(a['hp']+a['health_removed'])/m
                    died=any(h[1]['killed'] for h in grp)
                    if len(grp)<3 and not died: continue
                    own=any(o in a.get('taken_auras','') for o in map(str,OWN))
                    net=[(h[1]['health_removed']+(h[1].get('overkill') or 0))/m for h in grp]
                    while len(net)<3: net.append(net[-1])
                    R.append((s,start,net,died,min(h[1]['hp'] for h in grp)/m))
def proj(start,net,r):
    h=start; low=h
    for k,n in enumerate(net):
        if k: h=min(1,h+r)
        h-=n; low=min(low,h)
        if h<=0: break
    return low
for s in ('Holy','Arms','Elemental','Subtlety','Blood'):
    v=[r for r in R if r[0]==s]; dd=[r for r in v if r[3]]
    print(s,'n',len(v),'deaths',len(dd),'sum of net hits median %.2f max %.2f'%(st.median(sum(r[2]) for r in v),max(sum(r[2]) for r in v)))
    for r in (0,.05,.08,.10,.14): 
        p=[(proj(q[1],q[2],r),q) for q in v]
        print('   heal %.2f/s: under 10%%: %d  at or under 0: %d ; deaths projected under 10%%: %d of %d'%(r,sum(a<.1 for a,_ in p),sum(a<=0 for a,_ in p),sum(a<.1 for a,q in p if q[3]),len(dd)))
