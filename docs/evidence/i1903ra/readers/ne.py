import pickle
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s in D:
  for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    h=[e[0] for e in P['ev'] if e[2]=='damage' and e[4].get('target_entry')==244889]
    if not h: continue
    a=h[0]
    r=[(round(e[0]-a,1),e[2]+'.'+e[3],e[4].get('result'),e[4].get('kind'),e[4].get('stand_yd') and round(e[4]['stand_yd']),e[4].get('beside'),e[4].get('creatures')) for e in P['ev'] if e[2]=='pull' and a-40<e[0]<a+3 and (e[3]=='chain' and e[4].get('result') in('brings_one','stand_plan','regroup','draw') or e[3]=='leftover')]
    print(s,k,r[-7:])
