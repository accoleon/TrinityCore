"""stoprule.py: for each carry gather with joiners, the projection at each join: what fights, what is still undrawn, and whether a stop rule at 0.25 would have fired with a leg left to draw."""
from gproj import *
f=lambda n:[ENT[x] for x in ROUTE['blood'][n]]
def ch(s,t,lv,ents,draw=10):
    d=row(s,t); r=project(L,s,d,[T(lv,e,0,0,None,1) for e in ents],draw,burst=0.); return 1-math.exp(-r['all']) if 'all' in r else r['x']
p8,p9=f(8),f(9); S=[241816]*3; H=[245855]
for s,t,lv,n,steps in (('bb',309,24,'pull 8, pull 9 undrawn; Strikers at +39 s, pull 9 drawn +43 s, Spirit +47 s',[('8',p8),('8+Strikers',p8+S),('8+Strikers+9',p8+S+p9),('8+Strikers+9+Spirit',p8+S+p9+H)]),
  ('bd',295,24,'Spirit +27 s (1.2 s after the last leg), second Spirit +35 s',[('8+9',p8+p9),('8+9+Spirit',p8+p9+H),('8+9+2 Spirits',p8+p9+H+H)]),
  ('ac',175,20,'Spirit after the last leg',[('8+9',p8+p9),('8+9+Spirit',p8+p9+H)]),('ad',173,20,'',[('8+9',p8+p9),('8+9+Spirit',p8+p9+H)]),
  ('bd',475,24,'Strikers on the walk back',[('8 part',p8),('8+Strikers',p8+S)]),('bd',684,24,'',[('8+9+Spirit',p8+p9+H)])):
    print(s,lv,t,n,' | '.join('%s %.2f'%(a,ch(s,t,lv,b)) for a,b in steps))
