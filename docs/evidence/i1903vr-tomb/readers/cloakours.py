"""cloakours.py SET...: every Cloak of Shadows (aura 31224) of our Rogues over the whole key and how it was ordered: freeing from a prison (root_free) or a defensive order;
for whole keys the seconds since the last one as Sentinel of Winter is pulled."""
import sqlite3,sys,json,collections as C,statistics as st
from ev import *
W=C.Counter();gap=[];fight_=C.Counter()
for d in sys.argv[1:]:
    c=sqlite3.connect(f'file:../{d}/{d}.sqlite?mode=ro',uri=True)
    for S in base.keys(d):
        lo,hi,end=fight(S)
        for g,m in S['members'].items():
            if m[1] not in(259,260,261): continue
            T=[(t-S['start'])/1000 for t, in c.execute('select t from member_aura where run_id=? and guid=? and spell=31224 and what=0 order by t',(S['run'],g))]
            T=[t for i,t in enumerate(T) if t>-600 and (not i or t-T[i-1]>8)]
            F=[(t-S['start'])/1000 for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and type='root_free'",(S['run'],g)) if json.loads(p)['spell']==31224]
            for t in T: W['prison' if any(abs(t-f)<2 for f in F) else 'defensive']+=1;fight_['in the Avatar fight' if lo<=t<=hi else 'before' if t<lo else 'after']+=1
            if S['boss']:
                b=[t for t in T if t<S['to']];gap.append(round(S['to']-b[-1]) if b else 999)
print(sys.argv[1:],dict(W),dict(fight_),'seconds since the last Cloak at the pull of Sentinel of Winter',sorted(gap),'still recovering (under 120 s)',sum(x<120 for x in gap),'of',len(gap))
