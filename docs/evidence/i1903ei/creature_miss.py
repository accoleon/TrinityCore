import json,subprocess,collections
d=json.loads(subprocess.run(['zstd','-dc','/home/accoleon/wowmidnight-runtime/evidence/i1903ee/retail.json.zst'],capture_output=True).stdout)
lev={}
for l in open('/tmp/lev.tsv'):
    p=l.rstrip('\n').split('\t')
    if len(p)>=4 and p[0].isdigit(): lev.setdefault(int(p[0]),{})[int(p[1])]=(int(p[2]),int(p[3]))
g=collections.defaultdict(collections.Counter); spells=collections.defaultdict(collections.Counter)
for r in d['rows']:
    if not r[16]==1 and r[16] not in(0,1): continue
    if r[3]==1: g[r[2]][r[8]]+=1
    elif not r[9]: spells[(r[2],r[3])][r[8]]+=1
print('player flag',collections.Counter(r[16] for r in d['rows']).most_common(3))
import math
for e,c in sorted(g.items(),key=lambda kv:-sum(kv[1].values())):
    n=sum(c.values())
    if n<100: continue
    p=c[0]/n; print(e,d['names'].get(str(e),'?')[:26].ljust(26),lev.get(e,{}),'n',n,'miss %.2f+-%.2f%%'%(100*p,196*math.sqrt(max(p*(1-p),1e-9)/n)),{k:round(100*v/n,1) for k,v in sorted(c.items(),key=str)})
print('ABILITIES with a miss')
for (e,a),c in sorted(spells.items(),key=lambda kv:-kv[1][0]):
    if c[0]: print(e,d['names'].get(str(e)),a,dict(c))
json.dump([[e,a,dict(c)] for (e,a),c in spells.items()],open('/tmp/spells.json','w'),default=str)
