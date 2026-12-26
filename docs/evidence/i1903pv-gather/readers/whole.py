# Creatures that hit or were hit by the party by 60 s, those within 12 yd of the tank at 50-60 s, and the tank's loss from 12 s to the stand + 10 s.
from track import *
for n,(inst,st,m) in enumerate(K,1):
    o=key(n,inst,st,m,40,62,False)
    print(n,'most within 8 yd by 60 s',max(o[k][2] for k in o),'row',o[55] if 55 in o else None)
