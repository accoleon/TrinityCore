"""every recorded gather choice again: the largest set of the route's next pulls that the base takes and that the changed rules take
(change 1 the healer's row, 2 the creature that drains the others struck first, 3 `TakesTogether` for the gather's own choice). The third is not in
the tree for this choice: it changes no recorded gather. A line with base 0 is a first pack, which the server takes `forced` whatever its chance."""
from plib import *
B=lib('01f81c805f2','base'); N=lib(None,'tree')
dc=lambda r:r['tank']+r['oth'] if r['kill']>=0 else 1e9
CH=lambda d:1-math.exp(-d) if d<1e9 else 1.
def fight_at(s,lv,t):
    ser,ent,dead=F['DM'][s]; out=[]
    for g,v in ser.items():
        en=ent[g]
        if en not in SEED or v[0][0]>t or v[-1][0]<t: continue
        left=sum(a for x,a in v if x>t) if g in dead else hp(en,lv)-sum(a for x,a in v if x<=t)
        out.append((en,max(1e5,left)))
    return out
if __name__=='__main__':
    H=float(sys.argv[1]); tot=C.defaultdict(float)
    for s in F['DEC']:
        lv=F['LV'][s]
        for t,d in F['DEC'][s]:
            ps=[int(float(x)) for x in d['route_pulls'].split(',') if x.strip()]; n0=ps[0]
            if n0 not in ROUTE['blood']: continue
            f=[T(lv,en,0.,1.,h,99) for en,h in fight_at(s,lv,t)] if d['beside'] else []
            M=dict(d); M['party_heal']=max(d['party_heal'],H*F['MH'][s,'Holy'])
            lim=.2 if f else .25; res={}
            for name,L,m,rule in(('base',B,d,0),('new',N,M,1)):
                best=(0,None); al={}
                for k in range(1,min(d['pulls_total'],5)+1):
                    c=[p for p in range(n0,n0+k) if p in ROUTE['blood']]
                    if len(c)<k: break
                    tg=[T(lv,ENT[x],0.,0.,None,i+1) for i,p in enumerate(c) for x in ROUTE['blood'][p] if x in ENT]
                    if k>1 and len(tg)+len(f)>(d.get('gather_max') or 99): break
                    dr=(d['proj_draw_s'] or 10)*k/len(ps); kw=dict(lust=d['lust'])
                    r=project(L,s,m,f+tg,dr,**kw); ok=dc(r)<1e9 and CH(dc(r))<=lim and not r['meets']; ad=None
                    if not ok and rule and k+bool(f)>1 and not r['meets'] and dc(r)<1e9:
                        ap=sum(dc(project(L,s,m,[T(lv,ENT[x],0.,0.,None,1) for x in ROUTE['blood'][p] if x in ENT],4.,**kw)) for p in c)+(dc(project(L,s,m,f,0.,**kw)) if f else 0)
                        ad=CH(max(0,dc(r)-ap)); ok=ad<=.05 and CH(r['tank'])<=lim and CH(dc(r))<=.35
                    if ok: best=(k,(CH(dc(r)),r['kill'],ad))
                res[name]=best
            a,b=res['base'],res['new']
            if a[0]!=b[0]:
                c=range(n0,n0+max(b[0],1)); old=range(n0,n0+max(a[0],1))
                L0=[project(N,s,M,[T(lv,ENT[x],0.,0.,None,1) for x in ROUTE['blood'][p] if x in ENT],4.,lust=d['lust'])['kill'] for p in c if p not in old]
                sv=(a[1][1] if a[1] else 0)+sum(L0)-(b[1][1] if b[1] else 0)
                print(s,lv,round(t),'recorded',ps,'+',d['beside'],'| base',a[0],'new',b[0],'| chance',a[1] and round(a[1][0],2),'->',b[1] and round(b[1][0],2),'added',b[1] and b[1][2] and round(b[1][2],3))
