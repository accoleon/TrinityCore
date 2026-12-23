"""marks.py set: the stairs and the causeway by step for each key (seconds between steps), T from the Sentinel's end."""
from lib import *
import sys
for s in sys.argv[1:]:
    db=con(s)
    for k,inst in KEYS.items():
        pl=players(db,inst); es=encs(db,inst); se=[x for x in es if 'Sentinel' in x[1] and x[4]=='kill']; na=[x for x in es if 'Nalorakk' in x[1]]
        if not se: continue
        o=se[-1][3]; end=na[0][2] if na else o+900000; tk=[g for g,q in pl.items() if q=='Blood'][0]
        rows=[((t-o)/1000,f,ty,json.loads(p)) for t,f,ty,p in db.execute("select t,feature,type,payload from event where run_id=2 and guid=? and subsystem='Group' and t between ? and ? and feature in ('pull','passage','run','lead') order by t",(tk,o,end))]
        ev=[]
        for t,f,ty,d in rows:
            r=d.get('result')
            if f=='passage': 
                if ty in('means','step','result','settle','turn','cast','uncover'): ev.append((t,'P%s %s %s %s'%(d.get('passage'),ty,d.get('step') or r or '',d.get('means') or '')))
            elif ty=='route_pull': ev.append((t,'pull%s%s'%(d['route_pull'],'+' if d.get('added') else '')))
            elif ty=='pull' and r in('pulling','cleared','secured'): ev.append((t,r+' '+str(d.get('entry') or '')))
            elif ty=='leftover' and r in('overlap','walk_on','dead','joined'): ev.append((t,'lo:'+r))
            elif ty=='regroup' and r=='holding': ev.append((t,'hold '+d.get('why','')[:34]))
            elif ty=='chain' and r in('stand','gathered'): ev.append((t,r))
            elif ty in('prepull','prepull_spot'): ev.append((t,ty+' '+str(r)))
        print('==',s,k,' | '.join('%.0f %s'%e for e in ev), '| Nalorakk %.0f'%((end-o)/1000))
