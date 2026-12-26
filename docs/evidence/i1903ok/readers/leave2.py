# logs, first gather, last 24 s before the tank's stop: a dealer's yards to the tank (median, most), and the first second it is 10 yd and more nearer the stand than the tank: its way then
import re
src=open('leave.py').read().split("    o=[]\n")[0]
exec(src.split("for f in sorted")[0])
import pickle,glob
MED=[];MX=[];AH=[];SEC=[];n=0
for f in sorted(glob.glob('log-*.pkl')):
    g_={}; body=src[src.index("    rid=f[4:-4]"):]
    ns=dict(f=f,pickle=pickle,math=math,bisect=bisect,stops=stops)
    code="for _ in (0,):\n"+body
    exec(code,ns)
    if 's' not in ns or not ns['s']: continue
    pl,at,tank,s,stop=ns['pl'],ns['at'],ns['tank'],ns['s'],ns['stop']; o=[]
    for g,p in pl.items():
        if g==tank or any(k in p['spec'] for k in('Holy','Restoration','Mistweaver','Discipline','Preservation')): continue
        seq=[(t,at(g,stop+t),at(tank,stop+t)) for t in range(-24,1)]; seq=[x for x in seq if x[1] and x[2]]
        if len(seq)<8: continue
        n+=1; dd=[math.dist(a,b) for t,a,b in seq]; MED.append(S.median(dd)); MX.append(max(dd))
        a_=next(((t,math.dist(a,s),math.dist(b,s)) for t,a,b in seq if math.dist(a,s)+10<=math.dist(b,s)),None)
        if a_: AH.append(a_[1]); SEC.append(-a_[0])
        o.append(f"{p['spec'].split('-')[1][:8]} {S.median(dd):.0f}/{max(dd):.0f} "+(f'ahead {a_[0]}s way {a_[1]:.0f} tank {a_[2]:.0f}' if a_ else '-'))
    print(ns['rid'],'; '.join(o))
q=lambda v:[round(x) for x in S.quantiles(v,n=10)]
print(n,'dealers; median yd to the tank',q(MED),'most',q(MX)); print(len(AH),'go ahead: way then',q(AH),'seconds before the stop',q(SEC))
