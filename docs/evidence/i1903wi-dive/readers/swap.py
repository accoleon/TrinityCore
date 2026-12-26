"""swap.py FILE.sqlite...: keys whose gather drew the stand's pack before the lone Gatherer (`off_walk_first`) beside the others: whether the patrolling Spirit 11000565 joined before the second gather ended, deaths to its end, first pull to its end."""
from hunger import *
import importlib.util
T=C.defaultdict(list)
for p in sys.argv[1:]:
    for K in keys(p):
        ev=[(t,ty,d) for t,g,f,ty,d in K['ev'] if f=='pull']
        e=next((t for t,ty,d in ev if ty=='pull' and d.get('result')=='cleared' and (d.get('pull_n') or 0)>=2),HI)
        s=any(ty=='chain' and d.get('result')=='off_walk_first' and d.get('spawn_id')==11000620 for t,ty,d in ev)
        j=next((round(t) for t,ty,d in ev if ty=='engaged' and d.get('spawn_id')==11000565 and t<=e),None)
        T[s].append((K['label'],j,len([1 for t,_ in K['dead'] if 90<t<=e]),e))
for s,L in T.items(): print('stand pack first' if s else 'as planned',len(L),'patrol joined',sum(bool(x[1]) for x in L),[x[1] for x in L if x[1]],'deaths after second 90',sum(x[2] for x in L),'in',sum(bool(x[2]) for x in L),'keys; end median',round(q([x[3] for x in L])))
