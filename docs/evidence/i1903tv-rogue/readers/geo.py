"""geo.py: at each second 0 to 12 of a boss's or the ridge's fight: creatures alive in the fight, those within 10 yd of the Rogue, of the tank, the most within 10 yd of any place in melee reach of its victim or the boss, and the Rogue's distance to the boss."""
from ourrogue import *
import statistics as st
def tracks(S,t0,db=None):
    cs=C.defaultdict(list)
    if db is not None:
        d,rn,ent=db
        for t,u,x,y,h in d.execute('select t,unit,x,y,hp from creature_sample where run_id=? and instance_id=? and t between ? and ?',(rn,S['inst'],S['start']+(t0-3)*1000,S['start']+(t0+16)*1000)):
            if h: cs[u].append(((t-S['start'])/1000,x/100,y/100))
    else:
        r=ref(S['run']);pl=r.players()
        for k,v in r.positions().items():
            if int(k.split('.')[0]) in pl: continue
            cs[k]=[(x[0],x[2],-x[1]) for x in v if t0-3<=x[0]<=t0+16 and (x[4] is None or x[4]>0)]
    return cs
def table(S,t0,boss,db=None):
    cs=tracks(S,t0,db);life={}
    for t,g,u,e,sp,am in S['dmg']:
        if t0-15<t<t0+40 and am>0: a=life.get(u);life[u]=(a[0] if a else t,t,e)
    out=[]
    for s in range(0,12,1):
        q=t0+s;R=near(S['pos'][S['g']],q);K=near(S['pos'][S['tank']],q)
        al=[near(cs.get(u,[]),q,4) for u,(a,b,e) in life.items() if a-3<=q<=b];al=[x for x in al if x]
        if not R or not K or not al: out.append(None);continue
        n=lambda p:sum(math.dist(p,a[1:])<=10 for a in al)
        B=next((near(cs.get(u,[]),q,4) for u,(a,b,e) in life.items() if e==boss),None) if boss else None
        best=max(n((a[1]+r*math.cos(z*.4),a[2]+r*math.sin(z*.4))) for a in al for r in (0,4) for z in range(16))
        if B: bestb=max(n((B[1]+6*math.cos(z*.2),B[2]+6*math.sin(z*.2))) for z in range(32))
        else: bestb=None
        out.append((len(al),n(R[1:]),n(K[1:]),bestb,best,round(math.dist(R[1:],B[1:])) if B else None))
    return out
if __name__=='__main__':
    for place in sys.argv[1].split(','):
        boss=next((k for k,v in BOSS.items() if v==place),None);agg=C.defaultdict(list)
        def go(side,name,S,t0,db=None):
            T_=table(S,t0,boss,db)
            for i,x in enumerate(T_):
                if x and i>=1: agg[side].append(x)
            print(place,side,name,' '.join('/'.join(str(v) for v in x[:4] if v is not None) if x else '-' for x in T_))
        for run in RUNS:
            S=load(run)
            for t0,n in anchors(S):
                if n==place: go('log',run,S,t0)
        for a in sys.argv[2:]:
            nm_,p=a.split('=');d=sqlite3.connect(f'file:{p}?mode=ro',uri=True);rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
            for S in oload(p):
                for t0,n in oanchors(S):
                    if n==place: go(nm_,S['run'],S,t0,(d,rn,None))
        for k,v in agg.items(): print('##',place,k,'mean alive %.1f, within 10 yd of the Rogue %.1f, of the tank %.1f, best beside the boss %s, best place %.1f'%(st.mean(x[0] for x in v),st.mean(x[1] for x in v),st.mean(x[2] for x in v),'%.1f'%st.mean(x[3] for x in v if x[3] is not None) if boss else '-',st.mean(x[4] for x in v)))
