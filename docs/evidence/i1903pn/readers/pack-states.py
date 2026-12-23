from lib import *
import io,contextlib
A=C.defaultdict(list)
for g,r,X in srcs():
    if r=='27596246': continue
    P=pack(X)
    for s in SP:
        if s not in X: continue
        for w in windows(g,X,s,P):
            b=(8 if w['pack']<14 else 14 if w['pack']<17 else 17 if w['pack']<21 else 21) if w['pack']>=8 else 0
            A[s,b,g].append(w)
for s in SP:
    for b in(8,14,17,21):
        for g in('logs','ours'):
            w=A[s,b,g]
            if not w: continue
            print(s,b,g,'n',len(w),'pack %.1f struck %.1f'%(S.mean(x['pack'] for x in w),S.mean(x['n'] for x in w)),'k/s %.0f'%S.mean(x['dps'] for x in w),'idle windows %.0f%%'%(100*sum(not x['v'] for x in w)/len(w)),'haste %.0f%% major %.0f%%'%(100*sum(x['h'] for x in w)/len(w),100*sum(x['m'] for x in w)/len(w)), ' | '.join('%d%d: %d %.0f'%(h,m,len(q),S.mean(q)) for h in(0,1) for m in(0,1) for q in[[x['dps'] for x in w if x['h']==h and x['m']==m]] if q))
