import bisect
def at(v,t,maxgap=2500):
    k=bisect.bisect_left(v,(t,))
    if k==0 or k>=len(v): return None
    a,b=v[k-1],v[k]
    if b[0]-a[0]>maxgap: return None
    f=(t-a[0])/max(1,b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
