"""turned.py RUN..: i1903ib's turned_back.py's count on the slim pickle, each time with the lane that moved the member while it went back and whether it came nearer the tank by it."""
from common import *
for run in sys.argv[1:]:
    D=load(run); T=C.defaultdict(lambda:[0,0.0,0,0.0]); tot=0;lost=0; big=[]
    for (R,s),P in D.items():
        ro=roles(P); G={v:g for g,v in ro.items()}; ev=[(t,g,k,json.loads(p)) for t,g,k,p,x,y in P['ev'] if k in('pull.chain','controller.order','way.round','avoid.hazard','owner.claim','encounter.move','encounter.move_ability','knockback.started','encounter.walk','rotation.engage','steer.leg','spacing.out_of_melee','spacing.step_back','spacing.posture')]
        for t0,g0,k0,d0 in ev:
            if k0!='pull.chain' or d0['result']!='stand': continue
            for t1,g,k,d in ev:
                if k!='controller.order' or d.get('kind')!='pull_chain' or d.get('step')!='wait' or d['state'] not in('cancelled','landed') or not t0<=t1<=t0+45000: continue
                v=[(t,math.dist((x,y),(d0['wait_x'],d0['wait_y']))) for t,x,y,z in P['pos'][g] if t0<=t<=t1]
                best=1e9;down=False;top=0;tb=t0;tt=t0
                def note():
                    global tot,lost
                    yd=top-best; a,b=at(P,g,tb),at(P,g,tt); near=d2(a,at(P,G['tank'],tb))-d2(b,at(P,G['tank'],tt))
                    r=[(kk,dd) for t,gg,kk,dd in ev if gg==g and tb-700<=t<=tt]
                    ways=[dd for kk,dd in r if kk=='way.round' and dd['result'] in('back','round','trail','hold')]
                    ow=[dd['owner']+':'+dd['caller'] for kk,dd in r if kk=='owner.claim']
                    if any(kk=='knockback.started' for kk,dd in r): c='knocked back'
                    elif ways: c='way '+ways[-1]['result']+(' own' if 0 else '')
                    elif any(kk=='avoid.hazard' for kk,dd in r): c='hazard escape'
                    elif ow: c='claim '+ow[-1]
                    elif any(kk=='steer.leg' for kk,dd in r): c='leg '+[dd for kk,dd in r if kk=='steer.leg'][-1]['caller']
                    elif any(kk=='encounter.move_ability' for kk,dd in r): c='move ability'
                    elif any(kk.startswith('spacing') for kk,dd in r): c='posture'
                    else: c='other'
                    e=T[c]; e[0]+=1; e[1]+=yd; e[2]+=near<-3; e[3]+=max(0,-near)
                for t,q in v:
                    if q<best: best=q; tb=t if not down else tb; down=down and q>best; top=q
                    if q>best+5: 
                        down=True; 
                        if q>top: top=q; tt=t
                    elif down: down=False
                    if down and q<top-3: note(); tot+=1; lost+=top-best; best=q; tb=t; top=q; down=False
                if down: note(); tot+=1; lost+=top-best
    print('RUN',run,'turned back',tot,round(lost),'yd')
    for c,v in sorted(T.items(),key=lambda x:-x[1][1]): print('   %-34s %3d times %5.0f yd; farther from the tank by it %3d times, %4.0f yd'%(c,v[0],v[1],v[2],v[3]))
