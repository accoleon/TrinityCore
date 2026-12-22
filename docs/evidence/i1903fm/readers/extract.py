"""Every hit a creature landed on a party member in the Den of Nalorakk, and every protective cast, of one archive.
Usage: extract.py <set> <bots-events.sqlite> -> /tmp/i1903fm/h_<set>.pkl"""
import sqlite3,json,pickle,sys
s,db=sys.argv[1:3]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
bots={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
H=[]
for r,g,t,p in c.execute("select run_id,guid,t,payload from event where subsystem='Combat' and feature='damage' and type='taken' and map=2825 order by run_id,t,id"):
    q=json.loads(p)
    if not q.get('source_entry') or q['damage']+q['absorbed']<=0 or g not in bots: continue
    H.append((r,t,g,q['source_entry'],q['source'],q['spell'],q['school'],q['kind'],q['damage']+q['absorbed'],q['hp'],q['max_hp'],q['killed'],q.get('taken_auras') or '',q['absorbed'],q.get('original'),q['health_removed']))
C=[(r,g,t,json.loads(p)['spell']) for r,g,t,p in c.execute("select run_id,guid,t,payload from event where subsystem='Combat' and feature='rotation' and type='cast_verified' and map=2825 order by run_id,t")]
D=[(r,g,t,json.loads(p)) for r,g,t,p in c.execute("select run_id,guid,t,payload from event where subsystem='Combat' and feature='timeline' and type='defensive' order by run_id,t")]
I=[(r,g,t,json.loads(p)) for r,g,t,p in c.execute("select run_id,guid,t,payload from event where subsystem='Items' and feature='consumable' and type='used' and map=2825 order by run_id,t")]
pickle.dump(dict(bots=bots,H=H,C=C,D=D,I=I),open(f'/tmp/i1903fm/h_{s}.pkl','wb')); print(s,len(H),len(C),len(D),len(I))
