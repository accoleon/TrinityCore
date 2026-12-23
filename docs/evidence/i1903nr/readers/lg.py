import sys,json,pickle,collections as C
sys.dont_write_bytecode=True; sys.argv=['x']; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nr/tree/docs/evidence/i1903mj/readers'); import ref
m,r=ref.fight(); pl=r.players(); A,ab=r.master(); own=r.owner(); o={}
for n in ("Healing","DamageTaken","DamageDone","Casts","Buffs","Debuffs","Resources","Summons","Deaths"):
    try: o[n]=[dict(e,t=round(r.fs(e["timestamp"])-ref.OFF,3)) for e in r.events(n)]
    except Exception as x: print(n,'ERR',repr(x)[:300])
o.update(sp={i:p["spec"].split("-")[1] for i,p in pl.items()},A=A,ab=ab,own=dict(own) if hasattr(own,'items') else own)
pickle.dump(o,open('log.pkl','wb'),-1); print({k:len(v) for k,v in o.items()},o['sp'])
for n in o:
    if n in("sp","A","ab","own"): continue
    print(n,o[n][5] if len(o[n])>5 else o[n])
