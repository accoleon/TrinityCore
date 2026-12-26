import pickle,collections as C,statistics as S
r=pickle.load(open('/tmp/logstops.pkl','rb'))
print('logs',C.Counter(x['log'] for x in r))
g=C.defaultdict(list)
for x in r: g[(x['entry'],x['spell'],x['name'])].append(x)
m=lambda v:round(S.median(v),1) if v else None
for k,v in sorted(g.items(),key=lambda z:-len(z[1])):
    e=C.Counter(x['end'] for x in v)
    if not e['interrupt'] and not (e['other']+e['died']>.15*len(v)): continue
    iv=[x for x in v if x['end']=='interrupt']
    sh=[s for x in v if x['end']=='completed' for s in x['share']]
    print(k,'begun',len(v),dict(e),'tankyd',m([x['tank'] for x in v if x['tank'] is not None]),'share med/max',m(sh),max(sh or [0]),'| after',m([x['after'] for x in iv]),'d0',m([x['d0'] for x in iv if x['d0'] is not None]),'d1',m([x['d1'] for x in iv if x['d1'] is not None]))
    if k[1] in(1297778,1241214,1246687): print('    ',C.Counter((x['by'].split('-')[-1],x['with_']) for x in iv).most_common(14)); print('    ctrl',C.Counter(c[:2] for x in v if x['end'] in('other','died') for c in x['ctrl']).most_common(8))
print('ARC')
for x in g[(245139,1297778,'Arc Lightning')]:
    print(x['log'],x['t'],x['unit'],'tank',x['tank'],'near',x['near'],x['mem'],x['end'],x.get('by','').split('-')[-1],x.get('with_',''),x.get('after'),x.get('d0'),x.get('d1'),x.get('share'),x.get('ctrl',''))
