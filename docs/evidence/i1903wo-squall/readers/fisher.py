"""Fisher's exact test, two sided: a of n against b of m."""
from math import comb
def fisher(a,n,b,m):
    N=n+m;K=a+b;p=lambda x:comb(K,x)*comb(N-K,n-x)/comb(N,n)
    p0=p(a); return min(1,sum(p(x) for x in range(max(0,K-m),min(K,n)+1) if p(x)<=p0*(1+1e-9)))
if __name__=='__main__':
    import sys; print(round(fisher(*map(int,sys.argv[1:5])),4))
