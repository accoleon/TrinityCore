from var import *
s=sys.argv[1:]
L,o=table(s,[('merged rules, healer in reach only when logged so, curse as logged',dict(casts='log',heal=H,nocurse=False,leech=.6,reach=True)),('same, healer in reach',dict(casts='log',heal=H,nocurse=False,leech=.6)),
('BASE rules, curse one stack',dict(casts='rules',heal=H,leech=.6)),('A soothe+shiv',dict(casts='rules',heal=H,leech=.6,plan=(lambda s:s['f']<=.5),soothe=((10.,1),(30.,1)))),('A lag 3 s',dict(casts='rules',heal=H,leech=.6,plan=(lambda s:s['f']<=.5),soothe=((10.,1),(30.,1)),lag=3.)),('A no healer reach',dict(casts='rules',heal=H,leech=.6,plan=(lambda s:s['f']<=.5),soothe=((10.,1),(30.,1)),reach=True))])
for r,x in o['A soothe+shiv']:
    tot=sum(x['cause'].values()); F=[h for h in r['hits'] if x['t']-15<=h['t']<=x['t']]
    print(r['id'],round(x['t']),'by',x['src'],[(k,f'{100*v/tot:.0f}%') for k,v in x['cause'].most_common(4)],'intake/15s %.1fM'%(tot/1e6),'attackers',len({h['key'] for h in F}),'pb',x['pb'],'ci',x['ci'],'fbcd',round(x['fbcd']),'fbup',x['fbup'],'pool %.1f'%x['pool'],'mx',F[-1]['mx']//1000)
