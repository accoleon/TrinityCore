"""Where boss and tank stand at each Shattering Frostspike and Raging Squall of the +21 to +25 kills, where the cores fell, and the same for our tank_at spots (the boss walks straight at its tank and stops in melee reach; the script's edge polygon folds a core)."""
import sys,math,statistics as st
sys.path.insert(0,'../i1903dv')
from ref_geometry import Run,dist
E=[(4542.0,-5203.5),(4545.0,-5196.0),(4548.0,-5193.0),(4554.0,-5190.7),(4557.0,-5182.5),(4563.0,-5179.3),(4570.0,-5179.0),(4584.0,-5178.4),(4599.0,-5178.3),(4602.0,-5180.4),(4605.0,-5183.0),(4611.0,-5189.4),(4617.0,-5195.5),(4620.0,-5205.4),(4614.0,-5237.0),(4608.0,-5244.0),(4590.0,-5247.7),(4584.0,-5244.0),(4578.0,-5238.8),(4566.0,-5236.8),(4554.0,-5228.8),(4548.0,-5220.0),(4543.0,-5212.0)]
def arena(p,slack):
    x,y=p; ins=False; e=1e9
    for i in range(len(E)):
        ax,ay=E[i]; bx,by=E[i-1]
        if (ay>y)!=(by>y) and x<(bx-ax)*(y-ay)/(by-ay)+ax: ins=not ins
        dx,dy=bx-ax,by-ay; t=max(0,min(1,((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy))); e=min(e,math.hypot(x-ax-t*dx,y-ay-t*dy))
    return ins or e<=slack, ins, e
def cores(b,facing):
    out=[]
    for s in(1,-1):
        for k in(1,.75,.5,.25,0):
            p=(b[0]+15*k*math.cos(facing+s*math.pi/2),b[1]+15*k*math.sin(facing+s*math.pi/2))
            if k==0 or arena(p,1.5)[0]: out.append((p,15*k)); break
    return out
def follow(b,t,reach):
    d=dist(b,t); 
    if d<=reach: return b
    k=(d-reach)/d; return (b[0]+(t[0]-b[0])*k,b[1]+(t[1]-b[1])*k)
if __name__=='__main__':
    sm=[]
    for l in range(21,26):
        r=Run('/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_%d.json'%l); B=(r.boss[0],0)
        import collections
        tank=collections.Counter(e['targetID'] for e in r.ev if e['dt']=='DamageTakenF' and e.get('abilityGameID')==1 and e.get('sourceID')==r.boss[0]).most_common(1)[0][0]
        for ab,n in((1235623,'Squall'),(1235783,'Frostspike')):
            for e in r.ev:
                if e['dt']=='CastsE' and e['type']=='cast' and e.get('abilityGameID')==ab:
                    t=r.t(e); b=r.at(B,t,4); p=r.at((tank,0),t-1.5,1.5)
                    if not b: continue
                    wall=arena(b,0)[2]; row='+%d %-10s %5.1f boss (%.0f,%.0f) %4.1f yd from the edge, tank %s'%(l,n,t,*b,wall,p and '(%.0f,%.0f)'%p)
                    if n=='Frostspike':
                        cs=[r.pos[k][0][1:3] for k in r.pos if k[0] in r.core and 0<=r.pos[k][0][0]-t<16]; ds=sorted(dist(c,b) for c in cs); sm.append((l,wall,ds)); row+=', cores '+', '.join('%.1f yd'%d for d in ds)
                    print(row)
    print('Frostspikes with a core within 5 yd of the boss:',sum(1 for l,w,d in sm if d and d[0]<=5),'of',len(sm))
    print('\nour spots: Squall tank (4606,-5189), Frostspike tank (4566,-5182.5), else tank (4572,-5196.5)')
    for reach in(4.5,5.5,6.5):
        for start in((4587.1,-5213.5),(4575,-5220),(4571,-5190),(4590,-5200)):
            b1=follow(start,(4606,-5189),reach); b2=follow(b1,(4566,-5182.5),reach); f=math.atan2(-5182.5-b2[1],4566-b2[0]); cs=cores(b2,f); b3=follow(b2,(4572,-5196.5),reach)
            print(' reach %.1f from (%.0f,%.0f): Squall boss (%.1f,%.1f), Frostspike boss (%.1f,%.1f) facing %.0f deg, cores %s, then boss (%.1f,%.1f), %s yd from the cores'%(reach,*start,*b1,*b2,math.degrees(f)%360,'; '.join('(%.1f,%.1f) %.2f yd'%(*c,k) for c,k in cs),*b3,'/'.join('%.1f'%dist(b3,c) for c,k in cs)))
    for n,p in(('Squall',(4606,-5189)),('Frostspike',(4566,-5182.5)),('else',(4572,-5196.5))): print(' tank spot',n,'inside the edge by %.1f yd'%arena(p,0)[2],arena(p,0)[1],'from the arena rule centre %.1f'%dist(p,(4582,-5210)))
