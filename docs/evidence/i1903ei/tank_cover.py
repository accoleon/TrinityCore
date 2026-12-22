"""What removes the Brewmaster's damage, per 100 of the hits' size before absorbs: the reference and our archived runs.
Usage: tank_cover.py SCRATCH_DIR"""
import sqlite3,json,collections,sys
S=sys.argv[1]; R='Rq8vjW6TXLaMwYPA'
o=json.load(open(f'{S}/ref-{R}.json')); T=o['tank'][0]
raw=sum(tot for d,s,tot in json.load(open(f'{S}/hits-{R}.json')) if d['abilityGameID']!=124255)
c=collections.Counter()
for h in o['hl']:
    if h.get('targetID')!=T: continue
    c[('own' if h['sourceID']==T else 'other',h['abilityGameID'])]+=h.get('amount',0)
N={int(k):v[0] for k,v in o['ab'].items()}
print('reference, hits before absorbs %.0fM'%(raw/1e6)); refc=c
def show(c,raw,names):
    for (w,s),v in c.most_common(16): print(f'   {w:5} {s:8} {names.get(s,"?")[:28]:28} {100*v/raw:5.1f}')
show(c,raw,N)
for db in('df','dg','dj'):
    q=sqlite3.connect(f'file:{S}/{db}.sqlite?mode=ro',uri=True); tanks={g for g,in q.execute('select guid from bot where class=10')}
    c=collections.Counter(); raw=0
    for (p,) in q.execute("select payload from event where type='taken' and guid in(select guid from bot where class=10)"):
        x=json.loads(p)
        if x['spell']==124255: continue
        raw+=x['damage']+x['absorbed']
        for a in filter(None,x['absorbs'].split(',')):
            s,v=a.split(':'); c[('abs',int(s))]+=int(v)
    names={f'Player-1-{g:08X}' for g in tanks}
    for g,p in q.execute("select guid,payload from event where subsystem='Combat' and feature='heal' and type='done'"):
        x=json.loads(p)
        if x['target_guid'] in names: c[('own' if g in tanks else 'other',x['spell'])]+=x['effective']
    print(db,'hits before absorbs %.0fM'%(raw/1e6)); show(c,raw,N)
