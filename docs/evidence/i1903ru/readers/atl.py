import bisect,math
def at(tr,t):
    ts=[p[0] for p in tr]; i=bisect.bisect_left(ts,t)
    if i==0: return tr[0][1:] if tr[0][0]-t<1.5 else None
    if i==len(tr): return tr[-1][1:] if t-tr[-1][0]<1.5 else None
    a,b=tr[i-1],tr[i]
    if b[0]-a[0]>4: return None
    f=(t-a[0])/max(1e-6,b[0]-a[0]); return (a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]))
