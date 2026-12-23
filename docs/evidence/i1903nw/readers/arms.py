import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
s='Warrior-Arms'
# states: since last Colossus Smash 167105 (cast), Avatar 107574 span, victim struck by 167105 within dur
def run(srcs,ids,ref):
    R=C.defaultdict(list)
    for p in srcs:
        cs=sorted(t for t,x in p['c'] if x==167105); av=spans(p['a'],{107574},1)
        hitcs=C.defaultdict(list)
        for x in p['d']:
            if x[1]==167105: hitcs[x[4]].append(x[0])
        for x in p['d']:
            if x[1] in ids and not x[3] and not x[6] and x[5] not in BOSS:
                l=[t for t in hitcs[x[4]] if 0<=x[0]-t<10.2]
                a=any(u<=x[0]<=v for u,v in av)
                R[(x[1],bool(l),a)].append((x[2],x[0],x[4]))
    return R
ids=(50622,446005,845,7384,315961,1300660,12294,281000,260798)
ref=run([D['ref']['26968381'][s]],ids,1);oth=run([X[s] for r,X in D['ref'].items() if s in X and r!='26968381'],ids,1);our=run([X[s] for X in D['ours'].values()],ids,0)
for i in ids:
    n=[sum(len(v) for k,v in R.items() if k[0]==i) for R in(ref,oth,our)]
    for st in((0,0),(1,0),(0,1),(1,1)):
        k=(i,bool(st[0]),bool(st[1]))
        print(i,(N.get(i) or '')[:18],'CS' if st[0] else '--','AV' if st[1] else '--',' | '.join('%s share %3.0f%% med %.1f'%(g,100*len(R[k])/max(1,m),S.median(x[0] for x in R[k])/1000 if R[k] else 0) for g,R,m in zip(('ref','oth','our'),(ref,oth,our),n)))
