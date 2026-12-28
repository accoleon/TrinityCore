# folds the JSON of `mplus-compare audit` into one ranking: missing damage by member, class of creatures and ability
import json,sys,collections
G={'24504698':4,'26218741':4,'27700909':3,'27915621':3}
B={'241812':'Hoardmonger','244100':'Sentinel','246404':'Nalorakk'}
def f(x):
    if isinstance(x,(int,float)): return float(x)
    x=str(x).strip()
    if x in('-','','None'): return 0.
    m=1
    if x[-1]=='k': m=1e3;x=x[:-1]
    elif x[-1]=='M': m=1e6;x=x[:-1]
    return float(x)*m
rank=[]
for b in B:
  for r,n in G.items():
    d=json.load(open(f'w/audit.{r}.{b}.json'))
    for t in d['sections'][0]['tables']:
      if 'number of creatures' not in t['title']: continue
      spec=t['title'].split(':')[0].replace('--','').strip()
      rows=[[c for c in x] for x in t['rows']]
      al=[x for x in rows if x[0]=='all damage']
      rs=sum(f(x[2]) for x in al) or 1; os_=sum(f(x[6]) for x in al) or 1
      cls=[(x[1],f(x[2])/rs,f(x[3]),f(x[6])/os_,f(x[7]),f(x[11]),f(x[12])) for x in al]
      ref=sum(a*b for _,a,b,*_ in cls); our=sum(c*e for _,a,b_,c,e,*_ in cls)
      inn=sum(c[3]*(c[2]-c[4]) for c in cls if c[2] and c[4])
      mix=ref-our-inn
      print(f"{B[b][:11]:11} {r} {spec:20} ref {ref/1e3:5.0f}k ours {our/1e3:5.0f}k short {(ref-our)/1e3:5.0f}k | creatures {mix/1e3:5.0f}k within {inn/1e3:5.0f}k ||",' '.join(f"{c[0]}: {c[1]*100:.0f}/{c[3]*100:.0f}% {c[2]/1e3:.0f}/{c[4]/1e3:.0f}k" for c in cls))
print()
# abilities, summed over a member's bosses: missing M a key = lost a second x our seconds x keys
A=collections.Counter(); D=collections.defaultdict(list); tot=collections.Counter()
for b in B:
  for r,n in G.items():
    d=json.load(open(f'w/audit.{r}.{b}.json'))
    ts=d['sections'][0]['tables']; cs={x[0]:x[5] for x in ts[0]['rows']}
    for t in ts:
      if ': abilities' not in t['title']: continue
      spec=t['title'].split(':')[0].replace('--','').strip()
      c=t['cols']; ix={k:c.index(k) for k in('ability','ref cpm','ref hit/c','ref dmg/hit','ref /cs','ours cpm','ours hit/c','ours dmg/hit','ours /cs','lost /cs')} if isinstance(c[0],str) else None
      for x in t['rows']:
        lost=f(x[-7]) if ix is None else f(x[ix['lost /cs']])
        m=lost*cs[spec]*n/1e6
        rank.append((m,B[b],r,spec,x))
        tot[(B[b],r,spec)]+=m
rank.sort(key=lambda z:-z[0])
print(c)
for m,b,r,s,x in rank[:int(sys.argv[1]) if len(sys.argv)>1 else 90]:
    g=lambda k:f(x[ix[k]])
    print(f"{m:6.1f} {b[:11]:11} {r} {s:19} {x[1][:34]:34} cpm {g('ref cpm'):5.1f}/{g('ours cpm'):5.1f} h/c {g('ref hit/c'):5.1f}/{g('ours hit/c'):5.1f} hit {g('ref dmg/hit')/1e3:6.1f}k/{g('ours dmg/hit')/1e3:6.1f}k  /s {g('ref /cs')/1e3:5.1f}k/{g('ours /cs')/1e3:5.1f}k")
