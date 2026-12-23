from plib import *
import bisect
L=lib(None,'tree'); O=pickle.load(open('/tmp/i1903rm/slim.pkl','rb')); ROWS=pickle.load(open('/tmp/i1903rm/rows2.pkl','rb'))
def model_targets(r):
    """targets of the decision: the packs chosen (route pulls whole) and what fought already with the health it had left"""
    s,k,t,d=r['s'],r['k'],r['t'],r['d']; o=O[s,k]; lv=r['lv']; G=o['G']; tg=[]; ok=True; twenty=0
    if d['route_pulls']:
        for i,p in enumerate(d['route_pulls'].split(',')):
            n=int(p.split('.')[0]); 
            if n not in ROUTE['blood']: return None
            if n==21: twenty=i+1; continue
            for x in ROUTE['blood'][n]:
                if x in ENT: tg.append(T(lv,ENT[x],0,0,None,i+1))
        if twenty:
            left=d['chosen']-len(tg)
            for e in ([241876] if left==1 else [241872,241876,241911] if left==3 else [241872,241876,241911,241876]): tg.append(T(lv,e,0,0,None,twenty))
    ok=len(tg)==d['chosen'] or (d['patrols'] and len(tg)<=d['chosen'])
    if not ok:
        tg=tg[:d['chosen']] if len(tg)>d['chosen'] else tg
    n=0
    if d['beside']:
        ser=F['DM'][s+k][0]; ent=F['DM'][s+k][1]
        for g,(a,b) in G.items():
            if a<t-.2 and b>t and ent.get(g) in SEED:
                dealt=sum(v for x,v in ser[g] if x<=t); left=max(hp(ent[g],lv)-dealt,hp(ent[g],lv)*.02); tg.append(T(lv,ent[g],0,1,left,0)); n+=1
    return tg,ok,n
POS={}
for (s_,k_),o_ in O.items():
    for t,g,y,d,x,z in o_['pull']:
        if y=='engaged' and d.get('spawn_id'): POS.setdefault(d['spawn_id'],[]).append((d.get('home_x',d['x']),d.get('home_y',d['y'])))
POS={k:(sorted(a for a,b in v)[len(v)//2],sorted(b for a,b in v)[len(v)//2]) for k,v in POS.items()}
R5=("Blood","Holy","Arms","Elemental","Subtlety")
TAG=30.
def walk(r,tg):
    """arrivals: the tank's way from pack to pack at 8 yd a second less the draw's range"""
    d=r['d']; 
    if not d['route_pulls']: return tg
    w=0.; pr=None; at={}
    for i,p in enumerate(d['route_pulls'].split(',')):
        q=[POS[x] for x in ROUTE['blood'].get(int(p.split('.')[0]),[]) if x in POS]
        if q:
            c=q[0]
            if pr: w+=max(0,math.dist(pr,c)-TAG)/8
            pr=c
        at[i+1]=w
    return [x[:5]+[at.get(x[8],0.) if not x[6] else 0.]+x[6:] for x in tg]
def run(r,tg,**kw):
    d=r['d']; tg=walk(r,tg); L.trace(1); x=project(L,r['s']+r['k'],d,tg,d['proj_draw_s'],lust=d['lust'],**kw); b=(D*8000)(); n=L.traj(b,8000); L.trace(0)
    x['tr']=[tuple(b[i:i+8]) for i in range(0,n,8)]; return x
