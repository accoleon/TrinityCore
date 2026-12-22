"""Enemy forces of each route pull of a guide, from the stack's spawn table. usage (repository root): python3 forces.py GUIDE"""
import re,subprocess,collections,sys
g=sys.argv[1]
R={}
for l in open(g):
    m=re.match(r'route keystone (\d+) spawn (\S+)',l)
    if m: R[int(m[1])]=[int(x) for x in m[2].split(',')]
ids=[s for v in R.values() for s in v]
q=lambda s,db='world':[l.split('\t') for l in subprocess.run(['tools/observe/observe','i1903fl','db','--database',db,s],capture_output=True,text=True).stdout.strip().split('\n')[1:]]
P={int(a):(int(b),n) for a,b,n in q(f"SELECT c.guid,c.id,t.name FROM creature c JOIN creature_template t ON t.entry=c.id WHERE c.guid IN ({','.join(map(str,ids))})")}
W={241814:7,241813:5,241816:7,241808:8,241809:0,245855:25,241874:5,241872:9,241876:7,241911:7,241869:28,250478:50,245139:7,245143:5,245145:6,245190:5,245146:25,245148:0,244889:35}
tot=0
for n,v in sorted(R.items()):
    c=collections.Counter(P.get(s,(0,'MISSING'))for s in v); f=sum(W.get(e,-999)*k for (e,_),k in c.items()); tot+=f
    print(n,f,tot,dict((nm,k) for (_,nm),k in c.items()))
