"""topup.py SET OUT ROUTE:PULLS:TAGFROM=TAGTO,... : parties of SET (by the last two letters of their names) with new names, on ROUTE with PULLS done."""
import re,sys
src,out,route,pulls,pairs=sys.argv[1:6]
parts,cur,party=[],[],False
for line in open(src).read().split('\n'):
    if party and line and not line.startswith('  '): parts.append(cur); cur,party=[],False
    party=party or line.startswith('party '); cur.append(line)
parts.append(cur); res=[]
for pr in pairs.split(','):
    a,b=pr.split('=')
    p=next('\n'.join(p) for p in parts if any(re.match(r'bot \S+'+a+' ',l) for l in p))
    for n in re.findall(r'^bot (\S+)',p,re.M): p=re.sub(r'\b'+n+r'\b',n[:-2]+b,p)
    p=re.sub(r'(?m)^  keystone_route .*$','  keystone_route '+route,p); p=re.sub(r'(?m)^  pulls_done .*$','  pulls_done '+pulls,p)
    res.append(p.rstrip('\n'))
open(out,'w').write('\n\n'.join(res)+'\n')
