"""cone_replay.py WORKDIR : the stands of the cone in the stored fights (bosses.pkl) against BotConeStand's rule: how many were chosen while the member stood in
reach and no cone was due within 3 s, and the yards and idle seconds of the walks that followed. The bookkeeping of the rule, not a fight."""
import bisect,collections as C,json,math,pickle,sys
from table import idle
O=pickle.load(open(sys.argv[1]+'/bosses.pkl','rb'))[1]; NEAR=9.0; SLAM=(1234021,1235129)
A=C.defaultdict(C.Counter)
for x in O:
    if x['boss'][:3]!='The' or x['spec'] not in('Elemental','Restoration'): continue
    end=x['alive'][0][1]; g=idle(x['casts'],x['alive']); a=A[x['spec']]; a['fight s']+=end; slam=S=[]
    # the slam's leap precedes its cast; read from the party's rows of the cast's area
    slam=sorted({round(e[0],1) for y in O if y['enc']==x['enc'] and y['run']==x['run'] for e in y['ev'] if e[1]=='avoid.hazard' and any(f'"spell":{s}' in e[2] for s in SLAM)})
    st=[]
    for t,k,p,px,py in x['ev']:
        if t>end: break
        if k=='spacing.posture' and '"cone_stand"' in p:
            d=json.loads(p); i=bisect.bisect_left(slam,t-4); due=i<len(slam) and slam[i]<=t+4; st.append((t,d['boss_yd'],due))
        elif k=='encounter.walk' and '"cone_stand"' in p:
            d=json.loads(p); s=t-d['walk_s']; q=[z for z in st if s-.7<=z[0]<=t] or st[-1:]
            keep=bool(q) and all(NEAR-1.5<=z[1]<=NEAR+18.5 and not z[2] for z in q)
            i=sum(max(0,min(b,t)-max(c,s)) for c,b in g); w='kept place' if keep else 'still walks'
            a['walks '+w]+=1; a['yd '+w]+=d['walk_yd']; a['idle s '+w]+=i
    a['stands']+=len(st); a['stands in reach, no cone due']+=sum(NEAR-1.5<=z[1]<=NEAR+18.5 and not z[2] for z in st)
for s,a in A.items(): print(s,{k:round(v,1) for k,v in a.items()},'idle per 100 s, before',round(100*(a['idle s kept place']+a['idle s still walks'])/a['fight s'],1),'of it kept',round(100*a['idle s kept place']/a['fight s'],1))
