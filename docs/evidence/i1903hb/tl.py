"""tl.py RUN PARTY [NTH] : second by second tank timeline of a gather"""
from g import *
import sys,collections as C,math
def tl(q,upto=None,step=1.0):
    R=q['R'];tk=q['tank'];t0=q['t0']
    start=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and t>=t0-1]
    t0=start[0] if start else t0
    st=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result'] in('collapse_begin','stand','collapsed') and t>t0]
    end=upto or (st[0]+5-t0 if st else 40)
    print('=====',q['run'],q['party'],q['i'],'t0 %.1f'%t0)
    last=None
    b=C.defaultdict(list);tot=0
    for t,g,k,x,y,d in R:
        u=t-t0
        if u<-3 or u>end: continue
        i=math.floor(u/step)
        if g==tk and x: b[i].append(('pos',x,y))
        if g==tk and k=='damage.taken': b[i].append(('hit',d))
        if g==tk and k in('pull.chain','pull.secure','pull.approach') and d['result'] not in('stand_plan',): b[i].append(('ev',d['result'],d))
        if g==tk and k in('rotation.cast_verified','rotation.cast_unverified','cooldown.cast','consumable.used','steer.move','move.speed','order.issue'): b[i].append(('cast',d.get('name') or d.get('spell_name') or d.get('spell'),str(d.get('target'))[:18]))
    prev=None
    for i in range(int(-3/step),int(end/step)+1):
        L=b.get(i,[]);p=[(a[1],a[2]) for a in L if a[0]=='pos']
        yd=0
        for a in p:
            if prev: yd+=math.dist(prev,a)
            prev=a
        h=[a[1] for a in L if a[0]=='hit'];sw=[d for d in h if d['kind']=='melee']
        hp='%3.0f'%(100*h[-1]['hp']/h[-1]['max_hp']) if h else '  -'
        ev=' '.join((a[1]+('[%s %.0fyd %s]'%(str(a[2].get('spawn_id',''))[-3:],a[2].get('distance') or 0,a[2].get('name','')[:12]) if a[1] in('target','draw','defer','skip') else '')) for a in L if a[0]=='ev')
        ca=' '.join(str(a[1]) for a in L if a[0]=='cast')
        print('%3d (%6.0f,%6.0f) %4.1fyd hp%s hits%2d/%d lost%5.1f%% | %s | %s'%(i*step,*(prev or(0,0)),yd,hp,len([d for d in sw if d['health_removed']+d.get('absorbed',0)>0]),len(sw),sum(100*d['health_removed']/d['max_hp'] for d in h),ev,ca))
if __name__=='__main__':
    for q in gathers(int(sys.argv[3]) if len(sys.argv)>3 else 1):
        if q['run']==sys.argv[1] and q['party']==sys.argv[2] and (len(sys.argv)<4 or q['i']==int(sys.argv[3])): tl(q)
