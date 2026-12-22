"""Labels each idle stretch over 0.3 s of our dealers by what the bot did in it."""
import pickle,json,sys,bisect,math,collections as C
from pathlib import Path
SW={'Arms':3.0,'Subtlety':1.6,'Outlaw':1.6,'Feral':1.4}
def prep(x):
    """interval list [(a,b,priority,label)]"""
    iv=[];own=None;t0=x['lo']-12;tl=x['hi']+12;pool=None;melee=None;thr=None;tgt=None;notgt=None;stp=[]
    last_haz='';cw=None;rc=None
    for t,k,p,px,py in x['ev']:
        d=json.loads(p) if p[:1]=='{' else {}
        if k=='avoid.hazard': last_haz=f"{d.get('spell')}|{d.get('source')}"
        if k=='owner.claim':
            if own: iv.append((own[0],t,1,own[1]))
            own=(t,f"walk {d['owner']}:{d['caller']}"+(f" [{last_haz}]" if d['owner']=='hazard' else ''))
        elif k=='owner.release':
            if own: iv.append((own[0],t,1,own[1])); own=None
            else: iv.append((t-d.get('held_ms',0)/1000,t,1,f"walk {d['owner']}:{d['caller']}"))
        elif k=='encounter.walk': iv.append((t-d.get('walk_s',0),t,3 if d.get('chase') else 2,f"walk why={d.get('why')}{' chase' if d.get('chase') else ''}"))
        elif k=='rotation.pool':
            if d['what']=='open': pool=t
            elif pool: iv.append((pool,t,6,'waits for power')); pool=None
        elif k=='target.threat_hold': iv.append((t-0.2,t+1.0,2,'threat '+str(d.get('what'))))
        elif k=='rotation.interrupt' and d.get('what')!='kick': stp.append((t,d.get('cast_ms',0)/1000-d.get('left_ms',0)/1000,d['what']))
        elif k=='rotation.cast_refused': iv.append((t-0.05,t+0.6,5,'refused '+str(d.get('result'))[13:]))
        elif k=='spacing.posture' and d.get('what') in('ground_walk','ground_turn','wander_wait','dps_spot'): iv.append((t-0.1,t+0.8,4,'posture '+d['what']))
        elif k=='follow.follow': iv.append((t,t+1.5,5,'follow '+str(d.get('state'))))
        elif k=='target.assist': 
            if d.get('what')=='drop': notgt=t
            elif notgt is not None: iv.append((notgt,t,3,'no target')); notgt=None
        elif k=='controller.order' and d.get('kind')=='pull_chain' and d.get('state')=='accepted':
            st=str(d.get('step'))
            if cw: iv.append((cw[0],t,2.5,'chain order '+cw[1]))
            cw=(t,st)
        elif k=='controller.order' and d.get('kind')=='recovery' and d.get('state')=='accepted':
            if rc: iv.append((rc[0],t,0,'recovery '+rc[1]))
            rc=(t,str(d.get('step')))
        elif k=='controller.order' and d.get('kind')=='recovery' and d.get('state') in('landed','cancelled','failed') and rc and d.get('step')==rc[1]: iv.append((rc[0],t,0,'recovery '+rc[1])); rc=None
        elif k=='controller.order' and d.get('kind')=='pull_chain' and d.get('state') in('landed','cancelled','failed') and cw and str(d.get('step'))==cw[1]: iv.append((cw[0],t,2.5,'chain order '+cw[1])); cw=None
        elif k=='encounter.walk_out': iv.append((t,t+1.0,2,f"walk_out {d.get('spell')} {d.get('result','')}"))
        elif k in('shelter.target','shelter.hold','shelter.arrive'):
            iv.append((t if k!='shelter.hold' else t-.1,t+min(d.get('ms_until_calm',0),17000)/1000,0.5,'shelter from the wind'))
        elif k=='pull.move_refused': iv.append((t-0.2,t+0.8,4,'move_refused '+str(d.get('kind'))))
    if own: iv.append((own[0],tl,1,own[1]))
    if notgt is not None: iv.append((notgt,tl,3,'no target'))
    if cw: iv.append((cw[0],tl,2.5,'chain order '+cw[1]))
    if rc: iv.append((rc[0],tl,0,'recovery '+rc[1]))
    return iv,stp
def moved(x,a,b):
    P=x['dpos']; T=x.setdefault('_T',[q[0] for q in P]); i=max(0,bisect.bisect_left(T,a)-1); j=min(len(P)-1,bisect.bisect_right(T,b)); d=0
    for q,r in zip(P[i:j],P[i+1:j+1]): d+=math.dist(q[1:],r[1:])
    return d
def swinggap(x,a,b):
    if x['spec'] not in SW: return False
    s=x['swings'];i=bisect.bisect_right(s,a+.1);return not any(a<=t<=b for t in s) and ((s[i] if i<len(s) else x['hi'])-(s[i-1] if i else x['lo']))>SW[x['spec']]*1.3
def causes(x):
    iv,stp=prep(x);out=[]
    for a,b in x['gaps']:
        if b-a<0.3: out.append(('short gap <0.3s',b-a,a)); continue
        # split the stretch in 0.1 s slices; each takes the first label by priority
        n=max(1,round((b-a)/0.1)); L=[(p,q,pr,l) for p,q,pr,l in iv if q>a and p<b]; mv=moved(x,a,b); sg=swinggap(x,a,b); c=C.Counter()
        for i in range(n):
            t=a+(i+.5)*(b-a)/n; h=[(pr,l) for p,q,pr,l in L if p<=t<q]
            if h: c[min(h)[1]]+=(b-a)/n
            elif mv>3: c['moving, no walk row'+(', no swing' if sg else '')]+=(b-a)/n
            else: c['stands'+(', no swing' if sg else '')]+=(b-a)/n
        for k,v in c.items(): out.append((k,v,a))
    return out
if __name__=='__main__':
    r,o=pickle.load(open(Path(__file__).parent/(sys.argv[2] if len(sys.argv)>2 else 'gaps.pkl'),'rb')); tot={}
    for sp in sys.argv[1].split(','):
        for grp,f in (('gathers',lambda s:s[:6]=='gather'),('trash',lambda s:s=='trash'),('bosses',lambda s:s[0]!='g' and s!='trash')):
            v=[x for x in o if x['spec']==sp and f(x['sec']) and x['alive']>5]; a=sum(x['alive'] for x in v)
            if not a: continue
            c=C.Counter()
            for x in v:
                for k,s,_ in causes(x): c[k]+=s
            print(f"== {sp} {grp} combat {a:.0f} s, idle {100*sum(c.values())/a:.1f}%:"); print('   '+'; '.join(f"{k} {100*s/a:.1f}" for k,s in c.most_common(22)))
