"""pvalue.py A N B M: Fisher's exact test, two-sided, of A events in N against B in M."""
import sys
from math import comb
a,n,b,m=map(int,sys.argv[1:5]);k=a+b;T=comb(n+m,k);p=lambda x:comb(n,x)*comb(m,k-x)/T
print(f"{a} of {n} against {b} of {m}: p {sum(p(x) for x in range(max(0,k-m),min(n,k)+1) if p(x)<=p(a)*(1+1e-9)):.2g}")
