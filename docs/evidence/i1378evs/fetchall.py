import sys,json,gzip,re; sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import pageload
from pathlib import Path
C=Path('/home/accoleon/wowmidnight-runtime/cache/wowhead/npc'); L=pageload.shared()
d=[n for n in json.load(open('npcs.json')) if n['id']>=235000]
def pri(n):
    r=n.get('react') or [None]
    return 0 if -1 in r else 1 if 0 in r else 2
d=[n for n in sorted(d,key=pri) if pri(n)<2 and n.get('type')!=8]
print(len(d),flush=True)
bad=0
for n in d:
    p=C/('%d.html.gz'%n['id'])
    if p.exists() and p.stat().st_size>5000: continue
    try: pg=L.load('https://www.wowhead.com/npc=%d'%n['id'])
    except pageload.PageError as e:
        print('ERR',n['id'],e.detail,flush=True); bad+=1
        if bad>8: sys.exit('stop: refused')
        continue
    p.write_bytes(gzip.compress(pg.html.encode())); print(n['id'],len(pg.html),'g_mapperData' in pg.html,flush=True)
print('done')
