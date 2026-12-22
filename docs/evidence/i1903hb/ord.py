"""The gather's walk of the recorded plans (first and second gathers with a Party stand): straight-line yards from the puller through its legs to the stand, in the recorded order, without the tagger's creatures, and in the shortest order; and creature-yards (drawn creatures x yards)."""
import g,math,itertools,statistics as S,collections as C,sys
g.FILES=[(x,x+'.pkl') for x in('p50','p5','p6','c1','c2','c3','n1','s1','s2')]
XY={473:(4343.2,-5017.7),520:(4316,-5066.5),522:(4259.5,-5050.5),506:(4257.2,-5047.6),527:(4259,-5051.4),513:(4267.4,-5003),510:(4267.4,-5003),528:(4298.8,-5042.4),542:(4315.2,-5116),20:(4315.2,-5116),508:(4290.2,-5045.4),504:(4297.5,-5108.5)}
CNT={473:2,520:2,522:3,506:1,527:1,513:2,510:2,528:2,542:5,20:5,508:1,504:1}
D=math.dist
def L(a,o,e): 
    p=[a]+[XY[k] for k in o]+[e];return sum(D(x,y) for x,y in zip(p,p[1:]))
def CY(a,o,e):
    p=[a]+[XY[k] for k in o]+[e];n=0;s=0
    for i,(x,y) in enumerate(zip(p,p[1:])):
        s+=n*D(x,y); n+=CNT[o[i]] if i<len(o) else 0
    return s
rows=[]
for q in g.gathers(2):
    R=q['R'];tk=q['tank'];b=[(t,d) for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and t>=q['t0']-1]
    if not b: continue
    t0,bd=b[0];sp=[d for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='stand_plan' and t0<=t<t0+3];w=[d for t,gg,k,x,y,d in R if k=='pull.walk_plan' and d['result']=='planned' and t0<=t<t0+3]
    if not sp or sp[0]['kind']!='party' or not w: continue
    o=[int(z.split('+')[0][-3:]) for z in w[0]['order'].split(',')]
    if any(k not in XY for k in o): continue
    st=(sp[0]['x'],sp[0]['y']);a=(bd['x'],bd['y']);tags=sp[0]['tags']
    own=[k for k in o if D(XY[k],st)<=20 or k==504];rest=[k for k in o if k not in own]
    keep=[k for k in rest if not(tags and k in(510,513,522,527,506))]
    best=lambda r,f:min(itertools.permutations(r),key=lambda p:f(a,list(p)+own,st))
    v=best(keep,L);w2=best(keep,CY)
    print(q['run'],q['party'],q['i'],'tags',tags,'recorded',o,'%.0f yd'%L(a,o,st),'| no tags',keep+own,'%.0f'%L(a,keep+own,st),'| shortest',list(v)+own,'%.0f yd, %.0f cyd'%(L(a,list(v)+own,st),CY(a,list(v)+own,st)),'| least creature-yards',list(w2)+own,'%.0f yd %.0f cyd (recorded %.0f)'%(L(a,list(w2)+own,st),CY(a,list(w2)+own,st),CY(a,o,st)))
