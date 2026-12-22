"""The same count for our parties: creatures whose fight began on a member (pull/engaged) with an item area proc as the first hit, per party before The Hoardmonger, and the procs fired."""
import lib,collections
n=collections.Counter()
for s in lib.PARTIES:
    P=lib.Party(s);seen=set()
    for a,g,k,x,y,q in P.ev:
        if k=='damage/done' and q.get('spell') in(1310209,1310088) and 0<a<P.hoard: seen.add((g,q['spell'],round(a,1)))
    n['procs']+=len(seen)
print(n)
