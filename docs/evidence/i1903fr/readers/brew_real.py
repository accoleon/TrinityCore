"""i1903fd's replay with Fortifying Brew as it was here (nothing) and as it is now (retail's), and the health the row asks for."""
import sys; sys.path.insert(0,'/tmp/i1903fr/sim')
from var import *
B=dict(casts='rules',heal=H,leech=.6,soothe=((10.,1),(30.,1)),lag=1.)
hp=lambda x:(lambda s:s['f']<=x)
now=lambda s:s['natk']>=3
V=[('no effect (before), 50%',dict(plan=hp(.5),brewfx='none')),('real, 50%',dict(plan=hp(.5))),('real, 35%',dict(plan=hp(.35))),('real, 40%',dict(plan=hp(.4))),('real, 60%',dict(plan=hp(.6))),('real, 70%',dict(plan=hp(.7))),('real, 85%',dict(plan=hp(.85))),
 ('real, 3 attackers at any health',dict(plan=now)),('real, 35%, or 50% with 3 attackers',dict(plan=lambda s:s['f']<=.35 or s['f']<=.5 and s['natk']>=3)),('real, 50%, or 80% with 5 attackers',dict(plan=lambda s:s['f']<=.5 or s['f']<=.8 and s['natk']>=5)),('real, 50%, or any health with 6 attackers',dict(plan=lambda s:s['f']<=.5 or s['natk']>=6)),('real, never',dict(plan='none'))]
for s in (['dd','df','dg','dn'],['dj']):
    for reach in (False,True):
        print('healer as far as logged' if reach else 'healer in reach'); table(s,[(n,dict(B,reach=reach,**k)) for n,k in V])
print('logged Brewmasters, rules, 100k')
for n,k in V:
    print(f'{n:45s}',[len(run(ref(c),casts='rules',heal=100e3,**k)[0]) for c,_ in REFS])
