from plan import *
import collections
for p in P:
    for t,n,fe,ty,d in p['ev']:
        if (fe,ty)==('heal','done') and d.get('spell')==31616: print(p['id'],round(t,1),role(n),d['amount'],d['effective'],d['target_max_hp'],round(d['amount']/d['target_max_hp'],3))
