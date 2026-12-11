import sqlite3, json, sys
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro', uri=True)
enc=int(sys.argv[2]); name=sys.argv[3]
O,E=db.execute("select opened_ms, ended_ms from encounter where id=?",(enc,)).fetchone()
G=db.execute("select guid from bot where name=?",(name,)).fetchone()[0]
mins=(E-O)/60000
casts={}
for (p,) in db.execute("select payload from event where guid=? and type in ('cast_verified','cast_unverified') and t between ? and ?",(G,O,E)):
    s=json.loads(p)['spell']; casts[s]=casts.get(s,0)+1
names={44425:'Arcane Barrage',5143:'Arcane Missiles',30451:'Arcane Blast',1295924:'Prismatic Bolt',321507:'Touch of the Magi',365350:'Arcane Surge',235450:'Prismatic Barrier',153626:'Arcane Orb'}
print(f"encounter {enc} {name}: {E-O} ms")
for s,n in names.items(): print(f"  casts/min {n:18s} {casts.get(s,0):3d}  {casts.get(s,0)/mins:5.2f}")
rows=[json.loads(p) for (p,) in db.execute("select payload from event where guid=? and type='arcane_read' and t between ? and ?",(G,O,E))]
b=[r for r in rows if r['spell']==44425 and r['primary']]
full=[r['damage'] for r in b if r['salvo']>=25 and r['charges']>=4]
print(f"  Barrage primary hits {len(b)}; at 4 charges + 25 Salvo: {len(full)}, mean {int(sum(full)/max(1,len(full)))} (crit included)")
for lo,hi in ((0,12),(12,25),(25,99)):
    v=[r['damage'] for r in b if lo<=r['salvo']<hi]
    print(f"    salvo {lo}-{hi-1}: n {len(v)} mean {int(sum(v)/max(1,len(v)))}")
tom=[(json.loads(p)['amount'],json.loads(p)['victim']) for (p,) in db.execute("select payload from event where guid=? and type='spellhit' and json_extract(payload,'$.spell')=210833 and t between ? and ?",(G,O,E+15000))]
print("  Touch of the Magi explodes:", tom)
# non-crit full-Salvo Barrages outside Arcane Surge: pair each primary arcane_read with its spellhit row (same ms)
hits={}
for t,p in db.execute("select t,payload from event where guid=? and type='spellhit' and json_extract(payload,'$.spell')=44425 and t between ? and ?",(G,O,E)):
    d=json.loads(p); hits.setdefault((t,d['amount']),d)
vals=[];mods=None
for t,p in db.execute("select t,payload from event where guid=? and type='arcane_read' and json_extract(payload,'$.spell')=44425 and json_extract(payload,'$.primary')=1 and t between ? and ?",(G,O,E)):
    r=json.loads(p)
    h=hits.get((t,r['damage']))
    if h and not h['crit'] and r['salvo']>=25 and r['charges']>=4 and '365362' not in h['mods']:
        vals.append(r['damage']); mods=h['mods']
print(f"  non-crit Barrage at 4 charges + 25 Salvo outside Arcane Surge: n {len(vals)} mean {int(sum(vals)/max(1,len(vals)))} (hit-time mods e.g. {mods})")
