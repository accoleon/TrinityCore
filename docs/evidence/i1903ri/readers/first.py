import sys,math,bisect; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl')
def at(p,t):
    j=bisect.bisect_left(p,(t,)); c=[q for q in p[max(0,j-1):j+1] if abs(q[0]-t)<=6]
    return min(c,key=lambda q:abs(q[0]-t))[1:3] if c else None
for k,x in S.items():
    if k[:2]=='qr': continue
    print('==',k,'t:alive | per dealer: yd to tank/creatures struck/k/s')
    P={s:sorted(x.s['pos'][s]) for s in lib.SPECS} if x.s.get('pos') else None
    for sp in ('Subtlety','Arms','Elemental'):
        o=[]
        for t in range(8,84,6):
            d='-'
            if P:
                a,b=at(P[sp],t),at(P['Blood'],t); d=round(math.dist(a,b)) if a and b else '-'
            o.append(f"{d}/{len(set().union(*[x.hit[sp][q] for q in range(t,t+6)]))}/{sum(x.dmg[sp][q] for q in range(t,t+6))/6e3:.0f}")
        print(f"  {sp[:4]}",' '.join(o))
    print('  aliv',' '.join(f"{t}:{len(x.alive[t])}" for t in range(8,84,6)))
