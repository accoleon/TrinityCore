"""Deaths of the second gathers: seconds since the pack was gathered, the party's damage since then beside the log's best stretch of that length (90 to 200 s), own defensives and
externals ready at the fall. python3 second.py <archive> <run>"""
import sys,pickle,bisect,json
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nr/tree/docs/evidence/i1903nr-relief/readers')
from common import *
refs={str(r['run']):r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
def logbest(run,n):
    ev=sorted((e[0],e[1]) for u in refs[run]['U'].values() for e in u['ev'] if 85<=e[0]<215); T=[e[0] for e in ev]; S=[0]
    for e in ev: S.append(S[-1]+e[1])
    return max((S[bisect.bisect(T,a+n)]-S[bisect.bisect(T,a)] for a in range(85,int(max(86,215-n)))),default=0)
c=open_db(sys.argv[1]); run=int(sys.argv[2])
for n,i,s,rt,M in keys(c,run):
    if rt=='blood' or rt[4:] not in refs: continue
    G=[t for t, in c.execute("select t from event_row where run_id=? and type='chain' and payload like '%%\"result\":\"gathered\"%%' and guid in (%s) order by t"%','.join(map(str,M)),(run,))]
    first=True
    for ft,g,ready in falls(c,run,s,M,260):
        a=[x for x in G if x<ft]
        if len(a)<2: continue
        f=(ft-a[-1])/1000; d=c.execute("select sum(amount) from damage_done where run_id=? and guid in (%s) and t between ? and ?"%','.join(map(str,M)),(run,a[-1],ft)).fetchone()[0] or 0
        own=[spell(x[0]) for x in ready.get('own',[]) if not x[1] and not x[2]]; ext=[spell(x[1]) for x in ready.get('externals',[]) if not x[2] and x[0]!=g]
        l=logbest(rt[4:],f)
        print(f"{rt[4:]} {n} {(ft-s)/1000:6.1f} {M[g][2]:6} {str(M[g][1]):4} gather {len(a)} fight {f:5.1f} s, damage {d/1e6:6.1f}M log {l/1e6:6.1f}M = {d/max(1,l):.2f} | own ready {own or '-'} | externals ready {sorted(set(ext)) or '-'}{'' if first else ' | after another death'}"); first=False
