from var import *
B=dict(casts='rules',heal=H,leech=.6)
S=[('none',None),('Soothe>=1',((10.,1),)),('Soothe>=2',((10.,2),)),('Shiv>=1',((30.,1),)),('Soothe>=1 Shiv>=1',((10.,1),(30.,1))),('Soothe>=1 Shiv>=2',((10.,1),(30.,2))),('Soothe>=2 Shiv>=2',((10.,2),(30.,2))),('Soothe>=1 Shiv>=1 Paralysis>=2',((10.,1),(30.,1),(45.,2))),('Shiv>=1 Paralysis>=1',((30.,1),(45.,1)))]
for reach in (False,True):
    print('healer reach as logged' if reach else 'healer in reach')
    L,o=table(['dd','df','dg','dn'],[(n,dict(B,soothe=x,lag=1.,reach=reach)) for n,x in S])
