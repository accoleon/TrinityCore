"""cmp.py <before log> <after log> <before dberrors> <after dberrors>: lines of each that the other lacks, times and dates removed"""
import re,sys
from collections import Counter
def norm(l):
    l=re.sub(r'^\S+Z ','',l.rstrip('\n'))
    l=re.sub(r'^\d{4}-\d\d-\d\d[ _]\d\d:\d\d:\d\d(\.\d+)? ','',l)
    l=re.sub(r'\d+(\.\d+)? ?ms\b','T ms',l); l=re.sub(r'run \d+\)','run N)',l)
    return l
def rd(p,stop=None):
    out=[]
    for l in open(p,errors='replace'):
        out.append(norm(l))
        if stop and stop in l: break
    return out
b,a=rd(sys.argv[1],'World initialized'),rd(sys.argv[2],'World initialized'); db,da=rd(sys.argv[3]),rd(sys.argv[4])
for n,x,y in (('console',b,a),('DBErrors',db,da)):
    cx,cy=Counter(x),Counter(y); print(n,len(x),len(y),'same multiset',cx==cy,'same order',x==y)
    for t,d in (('before only',cx-cy),('after only',cy-cx)):
        for l,c in list(d.items())[:15]: print('  ',t,c,l[:230])
lb=[l for l in b if 'oaded ' in l or 'Initialized' in l or 'ndexed' in l]; la=[l for l in a if 'oaded ' in l or 'Initialized' in l or 'ndexed' in l]
print('Loaded lines',len(lb),len(la),'equal in order',lb==la)
