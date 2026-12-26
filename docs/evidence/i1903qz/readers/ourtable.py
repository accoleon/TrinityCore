import pickle,collections as C,statistics as S,math,sys
r=pickle.load(open(sys.argv[1],'rb'))
g=C.defaultdict(list)
for x in r: g[(x['entry'],x['spell'])].append(x)
md=lambda v:round(S.median(v),1) if v else None
def tank(x):
    for m in x['mem'].values():
        if m['role']=='tank': return math.hypot(m['x']-x['x'],m['y']-x['y'])
for k,v in sorted(g.items(),key=lambda z:-len(z[1])):
    e=C.Counter(x['end'] for x in v); sh=[s for x in v if x['end']=='completed' for s in x['share']]
    print(k,'begun',len(v),dict(e),'compl %.3f'%(e['completed']/len(v)),'tankyd',md([tank(x) or 0 for x in v]),'share',md(sh),max(sh or [0]),'after',md([x['after'] for x in v if x['end']=='interrupt']),'keys',len({(x['set'],x['inst']) for x in v}))
x=next(x for x in r if x['spell']==1297778); print({a:b for a,b in x.items() if a!='ev'}); print(x['ev'][:3])
