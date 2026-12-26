# set.stage: party blocks of two older stage files under new names.   mkstage.py PN_STAGE PB_STAGE > set.stage
# 6 parties of route log-23320902 (the first one of PN_STAGE), 4 of blood and 2 of log-24953478 (the first ones of PB_STAGE).
import re,sys
def blocks(path):
    out,cur=[],[]
    for l in open(path).read().split('\n'):
        cur.append(l)
        if 'keystone_route' in l: out.append((l.split()[-1],'\n'.join(cur))); cur=[]
    return out
pn,pb=blocks(sys.argv[1]),blocks(sys.argv[2])
first=lambda bs,r: next(t for n,t in bs if n==r)
suf=iter('abcdefghijkl')
for bs,r,n in ((pn,'log-23320902',6),(pb,'blood',4),(pb,'log-24953478',2)):
    for _ in range(n):
        t=first(bs,r); c=next(suf)
        for nm in re.findall(r'^bot (\S+)',t,re.M): t=re.sub(r'\b'+nm+r'\b',nm[:-2]+'r'+c,t)
        print(t+'\n')
