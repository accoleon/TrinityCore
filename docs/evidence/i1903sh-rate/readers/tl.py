"""Party damage by 10 s with creatures struck, by spec, and major casts. tl.py DB ROUTE KEY FROM TO"""
from aur import *
MAJ={121471:'SB',280719:'ST',185313:'SD',365350:'Surge',321507:'Touch',107574:'Avatar',167105:'CSm',227847:'Bstorm',446035:'Bstorm',265187:'Tyrant',114051:'Asc',114050:'Asc',426591:'GB',1236616:'LPot',1236994:'RPot',80353:'TW',2825:'BL',32182:'Hero',1297761:'VH'}
db,route,key,a,z=sys.argv[1:6]; a=int(a);z=int(z)
s=load_ref(route) if key=='log' else [o for o in load_ours(db,route) if o.name==key][0]
specs=[k for k,_ in C.Counter({q:sum(d[3] for d in s.dmg if d[1]==q) for q in {d[1] for d in s.dmg}}).most_common()]
print(key,'k/s by 10 s;',specs)
for x in range(a,z,10):
    D=C.Counter(); tg=C.defaultdict(set)
    for d in s.dmg:
        if x<=d[0]<x+10: D[d[1]]+=d[3]; tg[int(d[0])].add(d[4])
    n=sum(map(len,tg.values()))/10
    print(f'{x:4d} n{n:5.1f} {sum(D.values())/1e7:5.2f} M/s |',' '.join(f'{D[q]/1e4:5.0f}' for q in specs),'|',' '.join(f'{MAJ[c[2]]}' for c in s.casts if x<=c[0]<x+10 and c[2] in MAJ and MAJ[c[2]] not in('ST','GB')))
