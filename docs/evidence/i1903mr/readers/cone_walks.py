"""the walks to the side of the cone: what moved the boss, how far, how long, what was cast; and the place of the logs' ranged dealer and healer"""
import os
import pickle,json,math,sys,statistics as S,collections as C
sys.path[:0]=[os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../i1903ml/readers')]; sys.argv=['x','.']
from table import idle
from log_places import mk,samp,L
r,O=pickle.load(open('bosses.pkl','rb'))
for x in O:
    if x['boss'][:3]!='The' or x['spec'] not in('Elemental','Restoration'): continue
    g=idle(x['casts'],x['alive']); ov=lambda a,b: sum(max(0,min(b,q)-max(a,p)) for p,q in g)
    print('==',x['spec'],x['enc'],x['level'],round(x['alive'][0][1]))
    for t,k,p,px,py in x['ev']:
        d=json.loads(p) if p[:1]=='{' else {}
        if t>x['alive'][0][1]: break
        if k=='encounter.walk' and d.get('why')=='cone_stand': print(f"  {t:6.1f} walk {d['walk_s']:.1f} s {d['walk_yd']:.0f} yd idle {ov(t-d['walk_s'],t):.1f} ask {d.get('no_ask')} end {d.get('end')} casts",[c[2] for c in x['casts'] if t-d['walk_s']<=c[0]<=t])
        elif k=='spacing.posture' and 'cone_stand' in p: print(f"  {t:6.1f} pick boss_yd {d['boss_yd']:.1f} off {d['off_front_deg']:.0f} moved {d['boss_moved']} at ({px:.0f},{py:.0f}) to ({d['spot_x']:.0f},{d['spot_y']:.0f}) {math.hypot(px-d['spot_x'],py-d['spot_y']):.0f} yd")
Q=C.defaultdict(list)
for q in L:
    bp=mk(q['bpos']); tk=next(g for g,s in q['spec'].items() if s in('Blood','Guardian','Brewmaster') and not(s=='Blood' and 'Guardian' in q['spec'].values()))
    slams=[t for t,ty,a,x,y in q['bcast'] if a in(1234021,1235129)]
    for g,s in q['spec'].items():
        if s not in('Elemental','Restoration','Holy','Arms'): continue
        pp=mk(q['pos'][g]); tp=mk(q['pos'][tk])
        t=q['lo']
        while t<q['hi']:
            a,b,c=samp(pp,t),samp(bp,t),samp(tp,t)
            if a and b and c:
                near=[z for z in slams if -1<=z-t<=4]
                off=abs(math.remainder(math.atan2(a[1]-b[1],a[0]-b[0])-math.atan2(c[1]-b[1],c[0]-b[0]),2*math.pi))*57.3
                Q[s,'ref' if q['run']=='26968381' else 'log','slam' if near else 'else'].append((math.dist(a,b),off))
            t+=1
for k,v in sorted(Q.items()):
    d=sorted(z[0] for z in v); print(k,len(v),'yd to boss 10/50/90',*[round(d[int(f*(len(d)-1))],1) for f in(.1,.5,.9)],'within 65 deg of the tank side %',round(100*sum(z[1]<65 for z in v)/len(v)))
