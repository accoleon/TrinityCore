"""first_deaths.py DB RUN [WAVE LETTER]: the 13 s before each party's first death: hits, health, healing received. A guid is reused by later waves: the letter names the wave."""
import sqlite3,json,sys
DB=sys.argv[1]; run=int(sys.argv[2])
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
P={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='prepull' order by t",(run,)):
    if json.loads(p)['result']=='pull': P.setdefault(nm[g][-2:],t)
F={}
for t,g in c.execute("select t,guid from event where run_id=? and feature='death' and type='died' order by t",(run,)):
    s=nm[g][-2:]
    if s in P and t>P[s]+1000 and s not in F: F[s]=(t,g)
S={1234681:'Rav',1235125:'Heart',1234734:'Supp',1234846:'Spore',0:'melee'}
for s in sorted(F):
    t,g=F[s]; print('==',sys.argv[3]+s[-1] if len(sys.argv)>3 else s,nm[g][:5],round((t-P[s])/1000,1))
    h=0; hl=[(x,json.loads(p)) for x,p in c.execute("select t,payload from event where run_id=? and feature='heal' and type='done' and t between ? and ? and payload like ?",(run,t-13000,t,f'%Player-1-{g:08X}%'))]
    for x,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? order by t",(run,g,t-13000,t+20)):
        p=json.loads(p); got=sum(q['amount'] for y,q in hl if y<=x and q.get('target_guid')==f'Player-1-{g:08X}')
        print(f"   {(x-t)/1000:6.1f} {S.get(p['spell'],p['spell'])} orig {p['original']/1e3:.0f} dmg {p['damage']/1e3:.0f} abs {p.get('absorbed',0)/1e3:.0f} hp {p['hp']/1e3:.0f}/{p['max_hp']/1e3:.0f} healed so far {got/1e3:.0f}")
