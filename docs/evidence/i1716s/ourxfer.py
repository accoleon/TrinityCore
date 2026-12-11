import sqlite3,sys,json,statistics as st,collections
db,enc,caster=sys.argv[1],int(sys.argv[2]),sys.argv[3]
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
o,e=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
rows=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where type='spellhit' and t between ? and ? and json_extract(payload,'$.caster')=?",(o,e,caster))]
dmg=[(t,p) for t,p in rows if p['kind'] in('dmg','periodic') and p['amount']>0]
heal=[(t,p) for t,p in rows if p['spell']==81751]
dt=sorted(t for t,_ in dmg); by=collections.defaultdict(list)
for t,p in dmg:
    if sum(1 for x in dt if abs(x-t)<100)>1: continue
    hs=[q for u,q in heal if 0<=u-t<=80]
    n=len({q['victim'] for q in hs}); pos=sorted((q['amount']+q.get('absorbed',0))/p['amount'] for q in hs)
    if pos: by[n].append(pos[-1])
for n in sorted(by): print(n,'targets: best heal/damage median',round(st.median(by[n]),3),'n',len(by[n]))
