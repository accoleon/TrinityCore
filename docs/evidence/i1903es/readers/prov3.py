"""Deaths by a creature's swing: the tank's Provoke on that entry before the swing (cast_unverified row less its read delay), the add row of the killer, and the death's melee hits that came within 1 s after such a Provoke."""
import sqlite3,json
from classify import *
C={s:sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True) for s in SETS}
fix={}
if __name__=='__main__':
    for x in load():
        m=[(a,q) for a,q in hits(x) if q['spell']==0 and q['source'] in RAW and q['source']!='The Hoardmonger']
        if not m: continue
        tk=x['P']['mem']['tank']
        P=[(t,json.loads(p)) for t,p in C[x['s']].execute(f"select t,payload from event where run_id={x['P']['run']} and guid={tk} and subsystem='Combat' and feature='rotation' and type='cast_unverified' and json_extract(payload,'$.spell')=115546 and t between {x['t']-15000} and {x['t']+1500}")]
        P=[(t-p['read_ms'],p) for t,p in P]
        ad=[(t,json.loads(p)) for t,p in C[x['s']].execute(f"select t,payload from event where run_id={x['P']['run']} and guid in ({','.join(map(str,x['P']['mem'].values()))}) and subsystem='Group' and feature='pull' and type='add' and t between {x['t']-25000} and {x['t']}")]
        out=[]
        for a,q in m:
            pr=[a-t for t,p in P if p.get('target_entry')==q['source_entry'] and 0<=a-t<=1100]
            out.append((round((a-x['t'])/1000,1),q['source'][:12],pr)); 
            if pr: fix.setdefault(x['n'],[]).append(a)
        print(x['n'],order(x),group(x),out,'| provokes',[(round((t-x['t'])/1000,1),p.get('target','')[:12],p.get('on','')[:5]) for t,p in P][-3:],'| adds',[(round((t-x['t'])/1000,1),(p.get('name') or p.get('creature') or str(p.get('entry'))),p.get('link')) for t,p in ad if (p.get('entry')==m[-1][1]['source_entry'])][-3:])
    print('hits inside 1 s after Provoke:',fix); pickle.dump(fix,open('fix.pkl','wb'))
