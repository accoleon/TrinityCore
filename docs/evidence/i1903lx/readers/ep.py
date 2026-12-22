import pickle,json,sys,random
from cause import *
def ep(x,a,b,w=170):
    out=[f"--- {x['run']} {x['party']} +{x['level']} {x['spec']} {x['sec']} gap {a:.1f}..{b:.1f} ({b-a:.1f}s) moved {moved(x,a,b):.0f} yd g{x['guid']}"]
    last=None
    for t,k,p,px,py in x['ev']:
        if a-1.2<=t<=b+0.3 and k not in('metrics.aura','damage.pet_white','timeline.summary','follow.stop','controller.order','spacing.party_sight','facing.controller_end','facing.melee_side_facing','facing.cone','dispel.applied','dispel.ended','rotation.cast_verified' if b-a>40 else '') and not k.startswith(('timeline','controller.defensive')):
            if k==last and k in('spacing.posture','facing.melee_side_facing','facing.cone'): continue
            last=k; q=p[1:].replace('"','').replace('Creature-0-1-2825-0-','').replace('Player-1-000000','P')
            for z in ('strategy:native,','group:Party-0-0000000000','instance_id:'): q=q.replace(z,'')
            out.append(f"  {t-a:6.2f} {k} {q[:w]}")
    return '\n'.join(out)
if __name__=='__main__':
    r,o=pickle.load(open(Path(__file__).parent/'gaps.pkl','rb')); sp,secp,lab,n=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]); mn=float(sys.argv[5]) if len(sys.argv)>5 else 1.0
    L=[]
    for x in o:
        if x['spec'] in sp.split(',') and x['sec'].startswith(secp):
            G=dict(x['gaps'])
            for k,s,a in causes(x):
                if k.startswith(lab) and s>=mn: L.append((x,a,G[a],s))
    random.seed(4); tot=sum(l[3] for l in L); print(len(L),'episodes',round(tot),'s')
    for x,a,b,s in random.sample(L,min(n,len(L))): print(ep(x,a,b,int(sys.argv[6]) if len(sys.argv)>6 else 170)[:3200])
