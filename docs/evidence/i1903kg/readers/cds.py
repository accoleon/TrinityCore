"""cds.py REF PKL..: Arms: seconds of the first Avatar, Colossus Smash, Bladestorm; Avatar to Colossus Smash; swings on the Spirit in the Colossus Smash's first 8 s; damage of the warrior on the Spirit to +31"""
from common import *
def go(P):
    f=lambda S:next((c[0] for c in sorted(P['casts'],key=lambda c:c[0]) if c[1]=='Arms' and c[2] in S and c[0]>-6),None)
    a,c,b=f({107574}),f({167105}),f({227847,446035})
    x=next((k[3] for k in P['casts'] if k[1]=='Arms' and k[2]==167105 and k[0]==c),None)
    near=[h[5]==SPIRIT for h in P['hits'] if c is not None and h[1]=='Arms' and h[2] in(0,1,12294,7384,260798) and 0<=h[0]-c<8]
    return a,c,b,c-a if a is not None and c is not None else None,x==SPIRIT,sum(near)/len(near) if near else None,sum(h[3] for h in P['hits'] if h[1]=='Arms' and h[5]==SPIRIT and -10<=h[0]<31)/1e6
print('ref  Avatar %.1f Colossus Smash %.1f Bladestorm %.1f, between %.1f, at the Spirit %s, share of his single hits in the debuff on it %.2f, damage %.1f M'%go(pickle.load(open(sys.argv[1],'rb'))))
for f in sys.argv[2:]:
    Z=[go(P) for P in pickle.load(open(f,'rb')).values()]; m=lambda i:med([z[i] for z in Z if z[i] is not None])
    print(f[:2],'  Avatar %.1f Colossus Smash %.1f Bladestorm %.1f, between %.1f'%tuple(m(i) for i in range(4)),'at the Spirit %d of %d'%(sum(z[4] for z in Z),len(Z)),'share in the debuff %.2f damage %.1f M'%(m(5),m(6)),'| parties whose Colossus Smash was at the Spirit: %.1f M, others %.1f M'%(med([z[6] for z in Z if z[4]]) or 0,med([z[6] for z in Z if not z[4]]) or 0))
