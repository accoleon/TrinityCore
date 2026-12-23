import pickle,collections as C,re
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s in D:
  c=C.Counter();sp=C.Counter()
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    B=[(x[0],x[1],x[2] or 1e9) for x in P['enc']]
    for e in P['ev']:
        if e[2]=='encounter' and e[3]=='walk' and 'wanderer' in str(e[4].get('unused_why','')):
            z=next((n for n,a,b in B if a<=e[0]<=b),'trash'); c[z,P['mem'][e[1]][:4],e[4]['why'],re.sub(r'@\d+','',e[4]['unused_why'])[:40]]+=1
  print(s);[print('  ',v,x) for x,v in c.most_common(25)]
