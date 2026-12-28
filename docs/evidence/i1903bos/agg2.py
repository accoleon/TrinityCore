# folds the "by the number of creatures struck" tables of the audit JSON: missing M over our keys by member, class and ability at our own seconds of the class
import json,sys,collections
exec(open('agg.py').read().split('rank=[]')[0])
R=[];S=collections.defaultdict(float)
for b in B:
  for r,n in G.items():
    d=json.load(open(f'w/audit.{r}.{b}.json'))
    for t in d['sections'][0]['tables']:
      if 'number of creatures' not in t['title']: continue
      spec=t['title'].split(':')[0].replace('--','').strip()
      for x in t['rows']:
        if not f(x[2]) or not f(x[6]): continue
        k=f(x[6])*n/1e6
        R.append((k*(f(x[3])-f(x[7])),spec,B[b][:5],r,x[1],x[0],f(x[4]),f(x[8]),f(x[5])/1e3,f(x[9])/1e3,k*f(x[11]),k*f(x[12])))
for q in R:
    if q[5]!='all damage': S[(q[1],q[4],q[5])]+=q[0]
print('sum over bosses and logs: M missing'); 
for k,v in sorted(S.items(),key=lambda z:-z[1])[:60]: print(f"{v:6.1f} {k[0]:20} {k[1]:4} {k[2]}")
print()
for q in sorted(R,key=lambda z:-z[0])[:70]: print("%6.1f %-20s %-5s %s %-3s %-32s hits/s %.2f/%.2f per %.1f/%.1f fewer %.1f smaller %.1f"%q)
