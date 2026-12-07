import csv,math,collections
rows=list(csv.DictReader(open('/tmp/i1562/c.tsv'),delimiter='\t'))
by=collections.defaultdict(list)
for r in rows: r['g']=int(r['guid']); r['p']=tuple(map(float,(r['position_x'],r['position_y'],r['position_z']))); by[r['id']].append(r)
h=collections.Counter(); dz=collections.defaultdict(list); pk=set(); our=set(); pairs=[]
for e,L in by.items():
  O=[r for r in L if r['g']<10000000]; P=[r for r in L if r['g']>=99000000]
  for a in O:
    for b in P:
      d=math.dist(a['p'],b['p'])
      if d<6: h[int(d*2)/2]+=1; dz[int(d*2)/2].append(abs(a['p'][2]-b['p'][2]))
      if d<3: pk.add(b['g']); our.add(a['g']); pairs.append((a['g'],b['g'],round(d,2)))
for k in sorted(h): print(f'{k:4} {h[k]:3} median_dz={sorted(dz[k])[len(dz[k])//2]:.2f}')
print('pairs<3',len(pairs),'pack rows',len(pk),'ours',len(our))
open('/tmp/i1562/del.txt','w').write('\n'.join(map(str,sorted(pk))))
print([p for p in pairs if p[1]==99035079])
