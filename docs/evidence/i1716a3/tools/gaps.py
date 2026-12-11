import sqlite3, json, sys
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro', uri=True)
enc=int(sys.argv[2]); name=sys.argv[3]
O,E=db.execute("select opened_ms, ended_ms from encounter where id=?",(enc,)).fetchone()
G=db.execute("select guid from bot where name=?",(name,)).fetchone()[0]
ev=db.execute("select t,type,payload from event where guid=? and t between ? and ? and type in ('cast_verified','cast_unverified','cast','hazard','spellhit') order by t",(G,O,E)).fetchall()
last=O; gaps=[]; reasons={}
casts=[(t,json.loads(p)) for t,ty,p in ev if ty in ('cast_verified','cast_unverified')]
# missiles waves keep the bot busy: treat a 7268 hit as activity
act=sorted([t for t,ty,p in ev if ty in ('cast_verified','cast_unverified')] + [t for t,ty,p in ev if ty=='spellhit' and json.loads(p).get('spell')==7268 and json.loads(p).get('caster')==name] + [t for t,ty,p in ev if ty=='cast' and json.loads(p).get('what')=='face_hold_end'])
tot=0
for a,b in zip([O]+act, act+[E]):
    g=b-a
    if g>2000:
        tot+=g-1500
        why={}
        for t,ty,p in ev:
            if a<t<b and ty in ('cast','hazard'):
                d=json.loads(p); k=(ty, d.get('what'), d.get('gate'), (d.get('target') or d.get('source') or '')[:16])
                why[k]=why.get(k,0)+1
        gaps.append((round((a-O)/1000,1), round(g/1000,1), sorted(why.items(), key=lambda x:-x[1])[:3]))
print(f"idle (gaps > 2 s, minus 1.5 s each): {tot/1000:.1f} s of {(E-O)/1000:.1f} s")
for g in gaps: print(g)
