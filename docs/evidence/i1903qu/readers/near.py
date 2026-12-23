import csv,math
SP={r['guid']:r for r in csv.DictReader(open('/home/accoleon/wowmidnight-runtime/evidence/i1903pa/spawns.tsv'),delimiter='\t')}
for g in ('11000528','11000545','11000504','11000579','11000580','11000585'):
    a=SP[g]; print(g,sorted((round(math.dist([float(a[c]) for c in 'xyz'],[float(b[c]) for c in 'xyz'])),k,b['id']) for k,b in SP.items() if k!=g and b['id'].startswith('24'))[:6])
