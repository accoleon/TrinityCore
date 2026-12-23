import sys
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import walks as w, collections as C
A=C.defaultdict(lambda:[0,0,0,0,0,0,0]); last=C.defaultdict(lambda:(-99,-999))
print('key at walk_yd farthest | ride: saved s | pace lane alone: saved s | net | stand bound to a clock')
for k,s,n,W,Wt,far,_,clock,st in w.rows:
    # the pace lane's own saving on this walk (Death's Advance 45 s, party within 30 yd; Wind Rush Totem 120 s, 60 yd)
    da,wr=last[k]; was=last[k]; v=0
    if Wt>=8 and far<=30 and s-da>=45: v+=min(Wt*(1-1/1.35),3.5); da=s
    if W>=60 and Wt>=18 and s-wr>=120: v+=2.8; wr=s
    Y=W-35; save=Y/7-1.5-Y/14 if Y>0 else 0
    last_new=(da,wr); ride=far<=30 and save>=2+(3 if s-last[k][0]>=45 else 0)+(3 if W>=60 and s-last[k][1]>=120 else 0)
    if ride: last[k]=last[k]
    else: last[k]=(da,wr)
    r=A[k]
    r[0]+=v; r[1]+=save if ride else 0; r[2]+=ride; net=(save-v) if ride else 0; r[3]+=net; r[4]+=net if not clock else 0
    pot=save if far<=60 and save>=2 else 0; r[5]+=pot if not clock else 0
    if ride: print(k,'%.0f'%s,'%.0f yd'%W,'%.0f'%far,'| %.1f | %.1f | %.1f |'%(save,v,net),'yes' if clock else '')
print('key | rides | ride saves | pace lane saves on all walks | net of the rides | net without clock-bound stands')
T=[0]*5
for k in w.SUF:
    r=A[k]; print(k,'| %d | %.0f | %.0f | %.0f | %.0f'%(r[2],r[1],r[0],r[3],r[4])); T=[a+b for a,b in zip(T,(r[2],r[1],r[0],r[3],r[4]))]
print('mean | %.1f | %.1f | %.1f | %.1f | %.1f'%tuple(x/8 for x in T))
