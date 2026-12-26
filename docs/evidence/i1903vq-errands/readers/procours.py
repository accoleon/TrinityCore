"""procours.py ARCHIVE...: procs.py's count for our members: kicks at a creature the member strikes with nothing of its own in that tenth of a second, and the item strikes that come with them"""
import sqlite3,sys,json
from collections import Counter
PROC={1286970:'Unleashed Fire',1287663:'Lingering tick',1310088:'Acidbrood',1310209:'Void Eruption',1306639:'Venomfang'}
N=Counter()
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    for t,g,p in c.execute("select t,guid,payload from event_row where feature='rotation' and type='interrupt'").fetchall():
        p=json.loads(p)
        if p.get('what')!='kick': continue
        a=p.get('kick_spell') or 0
        for nm,o in(('kick',0),('1 s before',-1000)):
            w=c.execute("select distinct spell from damage_done where guid=? and t between ? and ? and kind!=2",(g,t+o-20,t+o+150)).fetchall(); w=[x[0] for x in w]
            if any(x not in PROC for x in w): continue
            N[nm,'n']+=1
            for x in w: N[nm,PROC[x]]+=1
for k,v in sorted(N.items()): print(*k,v)
