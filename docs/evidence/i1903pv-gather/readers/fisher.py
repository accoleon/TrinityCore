from math import comb
def f(a,b,c,d):
    n=a+b+c+d;r=a+b;k=a+c;p=lambda x:comb(r,x)*comb(n-r,k-x)/comb(n,k);p0=p(a);return sum(p(x) for x in range(max(0,k-(n-r)),min(r,k)+1) if p(x)<=p0+1e-12)
print('hill pj 7/12 pl 3/12',f(7,5,3,9))
print('d3 taunt draw -> not a straight way (24 keys): taunt drawn 10, hill 9; other 14, hill 1',f(9,1,1,13))
