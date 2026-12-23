"""first_hits_all.py CACHE: over every cached fight, a hit of a proc that strikes round its target (1310209, 1310088, 1306639) on a creature that had no event before, neither as target nor source,
with no other creature opened in the 8 s before: retail opens creatures out of combat with it."""
import gzip,json,os,sys,re,collections as C
d=sys.argv[1]; by=C.defaultdict(dict)
for f in os.listdir(d):
    if not f.endswith('.gz'): continue
    s=gzip.open(f'{d}/{f}','rt').read()
    m=re.search(r'code: ?\\"(\w+)\\"',s[:400]); g=re.search(r'fightIDs: ?\[(\d+)\]',s[:500])
    if not m or not g or 'events(' not in s[:400]: continue
    j=json.loads(s); rep=((j.get('data') or {}).get('reportData') or {}).get('report') or {}
    for v in rep.values():
        if isinstance(v,dict) and isinstance(v.get('data'),list):
            for e in v['data']:
                if e.get('fight') in(None,int(g[1])) and 'timestamp' in e: by[m[1],g[1]][(e['timestamp'],e.get('type'),e.get('sourceID'),e.get('sourceInstance'),e.get('targetID'),e.get('targetInstance'),e.get('abilityGameID'))]=e
A={1310209,1310088,1306639}; tot=C.Counter()
for k,ev in by.items():
    E=sorted(ev.values(),key=lambda e:e['timestamp']); 
    if len(E)<20000: continue
    src={e.get('sourceID') for e in E if e.get('abilityGameID') in A and e['type']=='damage'}
    if not src: continue
    seen={}; opened=[]; t0=E[0]['timestamp']; n=C.Counter()
    for i,e in enumerate(E):
        for a,b in ((e.get('targetID'),e.get('targetInstance')),(e.get('sourceID'),e.get('sourceInstance'))):
            if a is None or a in src: continue
            u=(a,b or 1)
            if u in seen: continue
            seen[u]=e['timestamp']
            if e['type']=='damage' and e.get('abilityGameID') in A and a==e.get('targetID'):
                volley=[x for x in E[max(0,i-60):i+60] if x['timestamp']-e['timestamp'] in range(-60,61) and x.get('abilityGameID')==e['abilityGameID'] and x.get('sourceID')==e['sourceID']]
                old=[round((e['timestamp']-seen[(x['targetID'],x.get('targetInstance') or 1)])/1000,1) for x in volley if (x['targetID'],x.get('targetInstance') or 1) in seen and (x['targetID'],x.get('targetInstance') or 1)!=u]
                rec=[round((e['timestamp']-t)/1000,1) for t in opened if e['timestamp']-t<8000]
                n[e['abilityGameID']]+=1
                print(k,round((e['timestamp']-t0)/1000,1),e['abilityGameID'],u,'centre candidates fought since',old[:6],'others opened within 8 s',rec[:6])
            opened.append(e['timestamp'])
    print(k,'events',len(E),dict(n))
