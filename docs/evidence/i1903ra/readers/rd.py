import pickle,collections as C
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s in D:
  c=C.Counter();r0=C.Counter()
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    for e in P['ev']:
        if e[2]=='pace' and e[3]=='ride':
            p=e[4]
            if not c: print({x:y for x,y in p.items()})
            c[p.get('case'),p.get('result'),str(p.get('why') or '')[:20]]+=1
            if p.get('result') in('struck','stands'): print(s,k,round(e[0]),P['mem'].get(e[1],'-')[:4],{a:b for a,b in p.items() if a not in('instance_id','party')})
  print(s,sorted(c.items(),key=lambda x:-x[1]))
