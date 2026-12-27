from math import comb
def f(a,b,c,d):
    n=a+b+c+d;r=a+b;k=a+c
    p=lambda x:comb(r,x)*comb(n-r,k-x)/comb(n,k)
    q=p(a);return sum(p(x) for x in range(max(0,k-(n-r)),min(r,k)+1) if p(x)<=q*(1+1e-9))
print("aim healer/dealer nearest 15/70 vs logs 26/37 p=%.4f"%f(15,70,26,37))
print("aim healer/dealer strict 12/32 vs logs 26/37 p=%.4f"%f(12,32,26,37))
print("tank 0/85 vs 0/63; nobody 3/88 vs 0/63 p=%.3f"%f(3,85,0,63))
