"""Runes of Unleashed Fire on an enemy with no other own damage on that enemy within 60 ms: the cast that carried them, and their share of all runes and of the party's damage."""
import lib,collections,bisect
C=collections.Counter();B=collections.Counter();T=collections.Counter()
for s in lib.PARTIES:
    P=lib.Party(s);R=P.role;hit=collections.defaultdict(list);cast=collections.defaultdict(list)
    for a,g,k,x,y,q in P.ev:
        if k in('damage/done','damage/white') and g and q.get('spell') not in(1286970,1310088,1310209,1287663): hit[g].append((a,q.get('spell')))
        if k in('rotation/cast_verified','rotation/cast_unverified','cooldown/cast','encounter/move_ability','heal/cast','rotation/dispel_cast','dispel/cast'):
            try: sp=int(q.get('spell') or 0)
            except ValueError: continue
            cast[g].append((a-(q.get('read_ms') or 0)/1000,sp,k))
    for g in hit: hit[g].sort()
    for g in cast: cast[g].sort()
    for a,g,k,x,y,q in P.ev:
        if k=='damage/done' and g: T['damage']+=q['amount'] or 0
        if k!='damage/done' or q.get('spell')!=1286970: continue
        T['runes']+=1;T['rune damage']+=q['amount'] or 0
        i=bisect.bisect_left(hit[g],(a-.06,));own=i<len(hit[g]) and hit[g][i][0]<=a+.06
        if own: continue
        T['no own hit beside']+=1
        c=[z for z in cast[g] if abs(z[0]-a)<=.12]
        C[(R[g],c[-1][1] if c else None)]+=1
print(dict(T));print(C.most_common(45))
