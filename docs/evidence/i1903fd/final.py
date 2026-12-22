"""Replay before and after: before = Fortifying Brew as cast now (3 attackers, any health) and no dispel; after = half health, Soothe every 10 s and Shiv every 30 s, 1 s after the enrage."""
from var import *
B=dict(casts='rules',heal=H,leech=.6)
now=lambda s:s['natk']>=3
half=lambda s:s['f']<=.5
D=dict(soothe=((10.,1),(30.,1)),lag=1.)
V=[('before',dict(plan=now)),('Fortifying Brew at half health only',dict(plan=half)),('Soothe and Shiv only',dict(plan=now,**D)),('after (both)',dict(plan=half,**D)),('after, Soothe and Shiv 3 s late',dict(plan=half,soothe=D['soothe'],lag=3.))]
for s in (['dd','df','dg','dn'],['dj']):
    for reach in (False,True):
        print('healer as far as logged' if reach else 'healer in reach'); table(s,[(n,dict(B,reach=reach,**k)) for n,k in V])
