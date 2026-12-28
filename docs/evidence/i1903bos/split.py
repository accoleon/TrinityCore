"""Missing damage over all 14 keys per boss, group and member: from the creatures struck at once, and at the same number of creatures.
Folds `mplus-compare audit --json` (w/audit.<log>.<boss>.json); keys per group from agg.py."""
exec(open('agg.py').read().split('rank=[]')[0])
rows=[]
for b in B:
  for r,n in G.items():
    d=json.load(open(f'w/audit.{r}.{b}.json'));ts=d['sections'][0]['tables']; cs={x[0]:x[5] for x in ts[0]['rows']}
    for t in ts:
      if 'number of creatures' not in t['title']: continue
      s=t['title'].split(':')[0]; al=[x for x in t['rows'] if x[0]=='all damage']
      rs=sum(f(x[2]) for x in al);os_=sum(f(x[6]) for x in al)
      ref=sum(f(x[2])/rs*f(x[3]) for x in al);our=sum(f(x[6])/os_*f(x[7]) for x in al)
      w=sum(f(x[6])/os_*(f(x[3])-f(x[7])) for x in al if f(x[3]) and f(x[7])); k=cs[s]*n/1e6
      rows.append((B[b],r,s,n,(ref-our)*k,(ref-our-w)*k,w*k))
print(f"{'boss':12}{'log':10}{'member':20}{'keys':>4}{'missing M':>11}{'creatures':>11}{'same count':>11}")
for x in sorted(rows,key=lambda x:-x[4]): print(f"{x[0]:12}{x[1]:10}{x[2]:20}{x[3]:4}{x[4]:11.1f}{x[5]:11.1f}{x[6]:11.1f}")
