"""slamhit.py: the unmitigated slam hits of the logs beside the same log's unmitigated Hearty Bellow, key level, and our original values of both (archives as arguments)"""
import pickle,json,glob,sys,sqlite3,statistics as S,collections
for rid in ('24748409','25841969'):
    d=pickle.load(open(f'logs/{rid}.pkl','rb')); rec=json.load(open(glob.glob(f'/home/accoleon/wowmidnight/docs/reference/mplus/*/{rid}.json')[0])); 
    v=collections.defaultdict(list)
    for e in d['DamageTaken']:
        if e['abilityGameID'] in(1235129,1234021,1235125,1234681) and e.get('targetID') in d['players']: v[e['abilityGameID'],bool(e.get('tick'))].append((e.get('unmitigatedAmount'),e.get('amount'),e.get('absorbed'),e.get('mitigated'),d['players'][e['targetID']]['spec'],round(e['t'],1),e.get('hitType')))
    print(rid,{k:rec.get(k) for k in('level','key','mythic_level','keystone')}, [k for k in rec][:14], rec.get('affixes'))
    for k,x in v.items(): print('  ',k,'n',len(x),'unmitigated median',S.median([y[0] or 0 for y in x]),'min',min(y[0] or 0 for y in x),'max',max(y[0] or 0 for y in x)); print('     ',x[:4])
for p in sys.argv[1:]:
    c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); print(p.split('/')[-2],[ (s,k,n,round(a),mi,ma) for s,k,n,a,mi,ma in c.execute("select spell,kind,count(*),avg(original),min(original),max(original) from damage_taken where spell in(1235129,1234021,1235125,1234681) group by 1,2")])
