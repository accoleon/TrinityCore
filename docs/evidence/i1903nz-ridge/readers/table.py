# the parts of the stretch, median by route: log, each set. A key's part counts once it is over. usage: table.py NAME=DB:RUN ...
import sys,sqlite3,pickle,statistics as S,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
D={}
for a in sys.argv[1:]:
    n,b=a.split('='); f,run=b.split(':'); d=sqlite3.connect(f"file:{f}?mode=ro",uri=True); T=C.defaultdict(lambda:C.defaultdict(list))
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=?",(int(run),)).fetchall():
        x=ours(d,int(run),inst,route,st)
        if not x: continue
        for i,v in enumerate(rows(x)):
            if v and not v['cut']: T[route][i].append((v['sec'],v['idle'],v['dmg']/max(1,v['sec']-v['idle']),v['dead']))
    D[n]=T
print('| route | part | log s | '+' | '.join(f'{n}: keys, s, idle s, M/s, deaths' for n in D)+' |\n|---|---|---|'+'---|'*len(D))
for r in ('blood','log-23320902','log-23351536','log-24460440','log-24953478'):
    L=rows(log(r,refs))
    for i,p in enumerate(N):
        c=[]
        for n,T in D.items():
            v=T[r][i]; c.append('-' if not v else f"{len(v)}, {S.median(x[0] for x in v):.0f}, {S.median(x[1] for x in v):.0f}, {S.median(x[2] for x in v):.1f}, {sum(x[3] for x in v)}")
        print(f"| {r} | {p} | {L[i]['sec']:.0f} (idle {L[i]['idle']:.0f}, {L[i]['dmg']/max(1,L[i]['sec']-L[i]['idle']):.1f} M/s) | "+' | '.join(c)+' |')
