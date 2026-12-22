"""Replay of the healer's stand with a comfort distance: every 0.5 s of a fight before a run-back state, the healer (its logged place plus the correction the rule
walked) steps toward a farthest living member that stays beyond `keep` yd for 1.5 s, by the shortest walk that brings every member within keep - 2.5, never during a cast
bar and never while it walks for another reason (its logged walk then ends at its logged place)."""
import pickle,json,math,bisect,sec,t2,collections,sys
ALL=pickle.load(open('sec_ours.pkl','rb')); PP={}
for s in('dd','df','dg','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')): PP[(s,P['run'],P['suf'])]=P
DATA=[]
for o in ALL:
    P=PP[(o['set'],o['run'],o['suf'])]; B,C=sec.our_casts(P); bars=sec.union([[c[0],c[0]+c[3]] for c in C if c[2]=='bar'])
    H=[]
    for r in t2.clean(o):
        for h in(0,500):
            t=r['t']+h; p=sec.interp(P['pos']['healer'],t); q=sec.interp(P['pos']['healer'],t+500)
            if not p or not q: continue
            M={m:sec.interp(P['pos'][m],t) for m in r['d'] if r['d'][m]<=60}; H.append((t,p,math.dist(p[:2],q[:2])>1,{m:(x,(r['hp'].get(m) or 100)) for m,x in M.items() if x},sec.cover(bars,t,t+500)>0))
    DATA.append(H)
pickle.dump(DATA,open('keepdata.pkl','wb'))
def run(keep,grace=1500,v=7.0,hurt=50):
    n=o43=out=lowout=lown=far=walk=mean=0; D=[]
    for H in DATA:
        ox=oy=0; since=None; walking=False; pt=None
        for t,p,mv,M,bar in H:
            if pt is None or t-pt>1500: ox=oy=0; since=None; walking=False
            pt=t; x,y=p[0]+ox,p[1]+oy
            if mv: ox*=.5; oy*=.5; walking=False; since=None; x,y=p[0]+ox,p[1]+oy
            elif keep and M:
                fx=max(M.values(),key=lambda a:math.dist(a[0][:2],(x,y)))[0]; d=math.dist(fx[:2],(x,y)); T=M.get('tank'); 
                # reachable at all: the two farthest members no more than twice the comfort apart
                if walking and d<=keep-2.5: walking=False; since=None
                if d>keep: since=since or t
                elif not walking: since=None
                if since and t-since>=grace and d>keep and not bar and not any(math.dist(a[0][:2],(x,y))<=40 and a[1]<hurt for a in M.values()): walking=True
                if walking and not bar:
                    # step along the direction that lowers the farthest distance; stop when a second member becomes the farthest
                    s=min(v*.5,d-(keep-2.5)); nx,ny=x+(fx[0]-x)/d*s,y+(fx[1]-y)/d*s
                    if max(math.dist(a[0][:2],(nx,ny)) for a in M.values())<d-.1: ox+=nx-x; oy+=ny-y; x,y=nx,ny; walk+=.5
                    else: walking=False
            if not M: continue
            n+=.5; ds=[(math.dist(a[0][:2],(x,y)),a[1]<80) for a in M.values()]; D.append(max(d for d,_ in ds)); out+=.5*any(d>40 for d,_ in ds); o43+=.5*any(d>43 for d,_ in ds); lowout+=.5*any(d>40 and l for d,l in ds); lown+=.5*any(l for _,l in ds)
    D.sort(); print(f'keep {keep or "logged":>6} | combat s {n:.0f} | farthest med {D[len(D)//2]:.0f} p90 {D[int(len(D)*.9)]:.0f} | a member >40: {out:.0f} s ({out/n:.1%}), >43: {o43:.0f} s | one below 80% >40: {lowout:.0f} s | >30: {sum(d>30 for d in D)/len(D):.0%} | walk added {walk:.0f} s ({walk/n:.1%})')
if __name__=='__main__':
    for k in(0,38,35,32,28): run(k)
    print('no walk while a member in reach is below 30 / 70 / 90%, keep 35'); [run(35,hurt=h) for h in(30,70,90)]
    print('keep 35, grace 0.5 / 3 s'); [run(35,grace=g) for g in(500,3000)]
