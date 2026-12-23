# each use of the 90 s cooldown: creatures struck in its window, share of the damage inside, for the logs and ours
import sys,sqlite3,json; sys.path[:0]=['/tmp/nw/r']
from st import *
DBP='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite'
db=sqlite3.connect(f'file:{DBP}?mode=ro',uri=True)
def t0(g):
    return db.execute("select min(t) from event where run_id=3 and guid=? and subsystem='Combat' and feature='damage' and type='done' and json_extract(payload,'$.target_entry')>0 and t>=(select min(t) from event where run_id=3 and guid=? and type='keystone')",(g,g)).fetchone()[0]
def run(lab,src,dur,out):
    H=[];sec=0;inn=0;tot=0;gap=[]
    for p,ts in src:
        d=p['d'];T=[x[0] for x in d];sec+=len({int(t) for t in T});tt=[]
        for t in sorted(ts):
            if not tt or t-tt[-1]>15: tt.append(t)
        gap+=[b-a for a,b in zip(tt,tt[1:])]
        for t in tt:
            v=d[bisect.bisect_left(T,t):bisect.bisect_left(T,t+dur)]
            w=C.defaultdict(set)
            for x in v: w[int((x[0]-t)//4)].add(x[4])
            dm=sum(x[2] for x in v)
            H.append((sum(len(q) for q in w.values())/(dur/4),any(x[5] in BOSS for x in v),dm/1000/dur)); inn+=dm
        tot+=sum(x[2] for x in d)
    b=[h for h in H if h[1]];q=[h for h in H if not h[1]]
    if not q: return
    print(lab,'casts/min %.2f'%(len(H)*60/sec),'boss',len(b),'trash',len(q),'mean creatures on trash %.1f'%S.mean(x[0] for x in q),'k/s inside: trash %.0f boss %.0f'%(S.mean(x[2] for x in q),S.mean(x[2] for x in b)),'gap %.0f'%S.median(gap),'share inside %.1f%%'%(100*inn/tot), sorted(round(x[0]) for x in q) if len(q)<20 else 'q25/50/75 '+str([round(x,1) for x in S.quantiles([x[0] for x in q],n=4)]))
def go(s,cast,buff,dur):
    print('==',s,N.get(cast),cast)
    for r,X in D['ref'].items():
        if s in X: run(r[:8],[(X[s],[x[0] for x in X[s]['a'] if x[2]==buff and x[1]=='applybuff'])],dur,0)
    o=[]
    for k,X in D['ours'].items():
        g=X[s]['g'];base=t0(g)/1000-X[s]['d'][0][0]
        o.append((X[s],[t/1000-base for t, in db.execute("select t from event where run_id=3 and guid=? and type='cast_verified' and json_extract(payload,'$.spell')=?",(g,cast))]))
    run('ours',o,dur,0)
go('Rogue-Subtlety',121471,121471,16); go('Warrior-Arms',107574,107574,20); go('Shaman-Elemental',114050,1219480,15)
