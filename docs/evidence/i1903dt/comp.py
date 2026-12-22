import csv,math,collections
N={241808:'Matr',241809:'Year',241813:'Gath',241814:'Tend',241816:'Strk',245855:'SPIR',245567:'Effi',241812:'BOSS'}
sp={int(r['guid']):(int(r['id']),float(r['position_x']),float(r['position_y']),int(r['MovementType'])) for r in csv.DictReader(open('spawns.tsv'),delimiter='\t')}
route=collections.defaultdict(list)
for r in csv.DictReader(open('route.tsv'),delimiter='\t'):
    if r['map_id']=='2825' and int(r['pull'])<=16: route[int(r['pull'])].append((int(r['spawn_id']),int(r['into_boss'])))
def packs(ids,link=10):
    ids=list(ids);root={i:i for i in ids}
    f=lambda i:i if root[i]==i else f(root[i])
    for a in ids:
        for b in ids:
            if math.hypot(sp[a][1]-sp[b][1],sp[a][2]-sp[b][2])<=link: root[f(a)]=f(b)
    g=collections.defaultdict(list)
    for i in ids:g[f(i)].append(i)
    return list(g.values())
if __name__=='__main__':
    for n,l in sorted(route.items()):
        print(n,'into',{x[1] for x in l},[[f"{N.get(sp[i][0],sp[i][0])}:{i-11000000}{'~' if sp[i][3] else ''}@{sp[i][1]:.0f},{sp[i][2]:.0f}" for i in p] for p in packs([x[0] for x in l])])
