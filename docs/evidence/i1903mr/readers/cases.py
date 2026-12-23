"""cases.py PKL.. : every set of touch circles of the stored fights: members' places and health as the first circle shows, the circles (seconds after
it, place), who touched each. One block a set for soak_replay.cpp."""
import pickle,json,math,sys,collections as C,statistics as S,bisect
def at(x,t):
    P=x['pos'];T=x.setdefault('_T',[p[0] for p in P]);i=min(max(bisect.bisect_right(T,t)-1,0),len(P)-1);return P[i][1:3]
MEL={'Arms','Subtlety','Feral','Outlaw'};TANK={'Blood','Brewmaster'};HEAL={'Holy','Restoration'}
out=open('sets.txt','w');n=0;L=C.defaultdict(list)
for f in sys.argv[1:]:
    r,O=pickle.load(open(f,'rb')); E=C.defaultdict(list)
    for x in O:
        if x['boss'][:3]=='The' and x['build'][:4]!='58ad': E[f,x['run'],x['enc']].append(x)
    for k,v in E.items():
        if len({x['spec'] for x in v})!=5: continue
        ci={}
        for x in v:
            hit=None
            for t,kk,p,px,py in x['ev']:
                if kk!='controller.order' or '"soak"' not in p: continue
                d=json.loads(p)
                if d['spell']!=1234740: continue
                if d['state']=='issued':
                    app=t-(12000-d['land_in_ms'])/1000; ci.setdefault(d['cast_id'],[app,None,None,None]); ci[d['cast_id']][0]=min(app,ci[d['cast_id']][0]); L[x['level'],x['spec']].append((d['hit_in_ms'],d['hit_loss_pct']))
                elif d['state']=='landed' and d['cast_id'] in ci: 
                    q=at(x,t); ci[d['cast_id']][1:]=[q[0],q[1],x['spec']]
        c=sorted(z for z in ci.values() if z[1]); sets=[]
        for z in c:
            if not sets or z[0]-sets[-1][0][0]>14: sets.append([])
            sets[-1].append(z)
        dead=min([d for x in v for d in x['died']] or [1e9])
        for s in sets:
            t0=s[0][0]
            if t0+12>dead: continue
            m=[at(x,t0) for x in v if x['spec'] in MEL]; b=(S.mean(q[0] for q in m),S.mean(q[1] for q in m))
            if math.dist(m[0],m[1])>10: continue
            n+=1; print('SET',f"{k[1]}-{k[2]}",v[0]['level'],round(t0,1),f"{b[0]:.1f} {b[1]:.1f}",len(s),file=out)
            for x in v: print(' M',x['spec'],'T' if x['spec'] in TANK else 'H' if x['spec'] in HEAL else 'M' if x['spec'] in MEL else 'R',*[f'{q:.1f}' for q in at(x,t0)],file=out)
            for z in s: print(' C',f"{z[0]-t0:.2f} {z[1]:.1f} {z[2]:.1f} {z[3]}",file=out)
print(n,'sets')
for k,v in sorted(L.items(),key=str): print(k,len(v),'hit in median',S.median(a[0] for a in v),'loss',S.median(a[1] for a in v))
