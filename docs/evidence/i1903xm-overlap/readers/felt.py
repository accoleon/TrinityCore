"""felt.py ARCHIVE...: each defensive the value rule presses: what the timeline expected, what the last seconds' loss made of it, and what truly landed over the defensive's stretch (8 s)."""
import sys,sqlite3,json
from statistics import median
from collections import defaultdict
A=defaultdict(list)
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    sp={g:s for g,s in c.execute('select guid,spec from keystone_member')}; last={}
    for t,g,p in c.execute("select t,guid,payload from event_row where feature='controller' and type='defensive_worth' order by t"):
        d=json.loads(p)
        if d['tank'] or g not in sp: continue
        if last.get((g,d['spell']),0)>t-10000: continue
        last[g,d['spell']]=t
        x=c.execute('select sum(coalesce(damage,0)+coalesce(absorbed,0)),max(max_hp) from damage_taken where guid=? and t between ? and ?',(g,t,t+8000)).fetchone()
        A[sp[g]].append((d['ahead_pct'],d['loss_pct'],100*(x[0] or 0)/(x[1] or 1e9),d['endangered'],d['deadly'],d['lost_pct'],d['hp_pct'],d['spell']))
for s,r in A.items():
    for n,q in (('not endangered',[x for x in r if not x[3]]),('endangered, timeline alone >= 25 %',[x for x in r if x[3] and x[0]>=25]),('endangered by the past loss, timeline < 25 %',[x for x in r if x[3] and x[0]<25])):
        if q: print(s,n,len(q),'| timeline 8 s',round(median(x[0] for x in q)),'| told loss',round(median(x[1] for x in q)),'| landed 8 s median',round(median(x[2] for x in q)),'| landed under 25:',sum(x[2]<25 for x in q),'| hp',round(median(x[6] for x in q)),'lost',round(median(x[5] for x in q)))
