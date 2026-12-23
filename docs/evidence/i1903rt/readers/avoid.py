"""avoid.py: whether another weight of the tank's damage or of a caster keeps the Totemcaller before the Mystic where no Warbringer stands, and what it costs in the match with the logs' targets"""
import worth,net; from worth import *
def h2(share): 
    worth.harm=lambda e:(SEED.get(e,(80000,5000))[1]+share*SEED.get(e,(80000,5000))[0])/1.2e6
TLs={k:tab([k]) for k in('26968381','22980036')}; TB={t:tab(G[t]) for t in('rga','rgb')}; ST={t:[(k,round(t0),nx-t0,al) for k in G[t] for t0,nx,al in starts(k)] for t in TB}
for tank in(.3,.4,.5,.6):
    for cs in(.08,.06,.05,.04):
        p={**P1,'call':1,'tank':tank,'caster':cs}; f=[]
        for k in TLs: CURVE[0]=TLs[k]; f.append(score(k,p)[0])
        o=[]
        for t in TB:
            CURVE[0]=TB[t]; T=K=O=Q=0; first=[]
            for k,t0,d,al in ST[t]:
                r=net.go(al,*TB[t],p,net.NET[t],d); T+=r[0]; 
                if any(v[0]==245143 for v in al.values()):
                    K+=r[1];O+=r[2];Q+=r[3]
                    if not any(v[0]==245146 for v in al.values()): first.append({245139:'M',245143:'T'}.get(al[pick2(al,None,p)][0],'x'))
            o.append('%s secs %.1f, Totemcaller fights tank %.1fM others %.1fM %s'%(t,T/4,K,O,''.join(first)))
        print('tank %.1f caster %.2f fit %.3f %.3f |'%(tank,cs,*f),' | '.join(o),flush=True)
