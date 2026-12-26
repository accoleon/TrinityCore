"""pz.py: probability of so few plays with a death after, given the pooled share (one-sided Fisher). pz.py A NA B NB: A of NA before, B of NB after."""
import sys
from math import comb
a,na,b,nb=map(int,sys.argv[1:]); k=a+b; n=na+nb
lo=sum(comb(nb,i)*comb(na,k-i) for i in range(0,b+1) if k-i<=na)/comb(n,k); two=sum(p for p in [comb(nb,i)*comb(na,k-i)/comb(n,k) for i in range(max(0,k-na),min(k,nb)+1)] if p<=comb(nb,b)*comb(na,a)/comb(n,k)*(1+1e-9))
print(f'{a} of {na} before, {b} of {nb} after: p so few {lo:.2f}, two-sided {two:.2f}')
