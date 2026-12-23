from lib import *
import sys
s,k,who,a,b=sys.argv[1:6]; db=con(s); pl=players(db,KEYS[k]); o=[x for x in encs(db,KEYS[k]) if 'Sentinel' in x[1]][0][2]; last=None
for g,q in pl.items():
    if q!=who: continue
    for t,x,y in pos(db,g,o+float(a)*1000,o+float(b)*1000):
        if (x,y)!=last: print('%.2f %.1f'%((t-o)/1000,math.hypot(x-4571.2,y+5228.1)),end='; '); last=(x,y)
print()
