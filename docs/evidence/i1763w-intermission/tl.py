import sqlite3,json,sys,collections
db=sys.argv[1]; enc=int(sys.argv[2]) if len(sys.argv)>2 else 1
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
o,e=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
B=int(sys.argv[3]) if len(sys.argv)>3 else 5
names={259927:'Nek',263050:'Echo',261509:'Amani'}
dmg=collections.defaultdict(lambda:collections.Counter()); bots=collections.defaultdict(lambda:collections.defaultdict(set))
for t,g,typ,p in c.execute("select t,guid,type,payload from event where subsystem='Combat' and feature='damage' and type in ('done','white','pet_white') and t between ? and ? and guid in (select guid from encounter_player where encounter=?)",(o,e,enc)):
    p=json.loads(p); ent=p.get('target_entry'); a=p.get('amount',p.get('original',0)) or 0
    k=names.get(ent,'other'); b=int((t-o)/1000//B*B)
    dmg[b][k]+=a; bots[b][k].add(g)
allb=set()
for b in sorted(dmg):
    d=dmg[b]; print(f"{b:4d}-{b+B:<4d}", '  '.join(f"{k}:{d[k]/B/1e6:5.2f}M/s({len(bots[b][k]):2d})" for k in ['Nek','Echo','Amani','other']))
