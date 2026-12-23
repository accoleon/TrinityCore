"""snow.py PICKLES: from the first blow of pull 16/17 to the first of 25/26/27: seconds of fight, walk, wait, recover; every stretch out of combat over 2 s; the pulls' first blow and last death."""
import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
for P in mj.load(sys.argv[1]):
    o=keys.build(P); pl=o['pulls']; f=lambda r: min(x[0] for x in pl[r]) if pl.get(r) else None
    A=[f(r) for r in(16,17) if f(r)]; B=[f(r) for r in(25,26,27) if f(r)]
    if not A or not B: print(P['s'],'none'); continue
    a,b=min(A),min(B); cl=o['cls'][int(a):int(b)]; k=C.Counter(cl)
    val=[f(r) for r in(10,11,12) if f(r)]
    print(f"{P['s']} +{P['lv']} snow field {a:.0f}-{b:.0f} = {b-a:.0f} s fight {k['fight']} walk {k['walk']} wait {k['wait']} recover {k['recover']} | deaths {sum(a<=t<b for t,_ in o['died'])}")
    i=int(a); 
    while i<int(b):
        if o['cls'][i]=='fight': i+=1; continue
        j=i
        while j<int(b) and o['cls'][j]!='fight': j+=1
        if j-i>2: print('     out of combat',i,j-i,dict(C.Counter(o['cls'][i:j])),'after pulls',[r for r in pl if any(i-25<=(x[1] or 0)<=i+1 for x in pl[r])],'next',[r for r in pl if any(j-1<=x[0]<=j+4 for x in pl[r])])
        i=j
    print('     pulls',{r:(round(min(x[0] for x in pl[r])),round(max((x[1] or 0) for x in pl[r])),len(pl[r])) for r in range(14,29) if pl.get(r)})
