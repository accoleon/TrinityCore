from var import *
B=dict(casts='rules',heal=H,leech=.6)
D=dict(soothe=((10.,1),(30.,1)),lag=1.)
hp=lambda a:(lambda s:s['f']<=a)
V=[('as cast now: 3 attackers, any health',lambda s:s['natk']>=3),('35%',hp(.35)),('50%',hp(.5)),('60%',hp(.6)),('70%',hp(.7)),('60% or rate>.6',lambda s:s['f']<=.6 or s['rate']>.6),('50% or 6 attackers and 80%',lambda s:s['f']<=.5 or s['natk']>=6 and s['f']<=.8),('50% or 6 attackers',lambda s:s['f']<=.5 or s['natk']>=6),('35% or 6 attackers',lambda s:s['f']<=.35 or s['natk']>=6),('50% or 8 attackers',lambda s:s['f']<=.5 or s['natk']>=8)]
for s in (['dd','df','dg','dn'],['dj']):
    for nm,k in(('dispels, healer in reach',D),('dispels, healer as logged',dict(D,reach=True)),('no dispels, healer in reach',{})):
        print(nm); table(s,[(n,dict(B,plan=p,**k)) for n,p in V])
for c,n in REFS: print(n,[(q,len(run(ref(c),casts='rules',heal=H,plan=p)[0])) for q,p in V])
