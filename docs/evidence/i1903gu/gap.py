"""How far a Tender goes from one Earth Bolt's start to the next, and how long the gap is: after a finished cast and after an interrupt."""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
def rep(tag,Z):
    for k in('finished','interrupted'):
        z=[a for a in Z if a[0]==k]
        if z: print('%-6s %-11s n %3d start to start %.1f s (p25 %.1f p75 %.1f) walked %.1f yd (p25 %.1f p75 %.1f) free s %.1f | speed when walking %.1f'%(tag,k,len(z),med([a[1] for a in z]),*[sorted(a[1] for a in z)[int(len(z)*q)] for q in(.25,.75)],med([a[2] for a in z]),*[sorted(a[2] for a in z)[int(len(z)*q)] for q in(.25,.75)],med([a[3] for a in z]),st.median([a[2]/a[3] for a in z if a[3]>.3] or [0])))
Z=[]
for far in(12,):
  for n in PARTIES:
    o=load(n); tk=[(t,x,y) for t,g,k,x,y,p in o.ev if g==o.tank and x]; tt=[a[0] for a in tk]
    for (e,low),cs in o.casts.items():
        if e!=241814: continue
        B=[(t,p) for t,b,p in cs if b and 'caster_x' in p]; ints=[t for t,g,p in o.kick if p['victim_guid']==low and p['result']=='interrupted']
        for (a,p),(b,q) in zip(B,B[1:]):
            if b-a>14: continue
            k=tk[min(len(tk)-1,bisect.bisect(tt,a))]; d=math.hypot(k[1]-p['caster_x'],k[2]-p['caster_y'])
            if d<=far: continue
            i=[t for t in ints if a<=t<=a+2.7]; free=b-(i[0] if i else a+2.5)
            Z.append(('interrupted' if i else 'finished',b-a,math.hypot(q['caster_x']-p['caster_x'],q['caster_y']-p['caster_y']),free))
rep('ours',Z)
Z=[]
for r in pickle.load(open('/tmp/gu/refs.pkl','rb')):
    if r['e']!=241814: continue
    B=[t for t,y,a in r['casts'] if y=='begincast' and a==1241214]; fin=[t for t,y,a in r['casts'] if y=='cast' and a==1241214]; ps=r['pos']
    def at(t):
        c=[a for a in ps if abs(a[0]-t)<1]; return min(c,key=lambda a:abs(a[0]-t)) if c else None
    for a,b in zip(B,B[1:]):
        if b-a>14: continue
        p,q=at(a),at(b); k=[z for z in r['tank'] if abs(z[0]-a)<2]
        if not p or not q or not k: continue
        if math.hypot(k[0][1]-p[1],k[0][2]-p[2])<=8: continue
        i=[t for t,*_ in r['ints'] if a<=t<=a+2.7]; f=[t for t in fin if a<=t<=a+3]
        if not i and not f: continue
        Z.append(('interrupted' if i else 'finished',b-a,math.hypot(q[1]-p[1],q[2]-p[2]),b-(i[0] if i else f[0])))
rep('refs',Z)
o=load('ta')
for t,b,p in o.casts[(241814,207)]:
    if b and t<340 and 'caster_x' in p: print(round(t,1),p['spell'],round(p['caster_x'],1),round(p['caster_y'],1),p['victim_yd'],p['nearest_yd'],p['home_yd'])
print('ours finished (free s, yd), both ends far:'); 
Z=[]
for n in PARTIES:
    o=load(n); tk=[(t,x,y) for t,g,k,x,y,p in o.ev if g==o.tank and x]; tt=[a[0] for a in tk]
    dd=lambda t,p:(lambda k:math.hypot(k[1]-p['caster_x'],k[2]-p['caster_y']))(tk[min(len(tk)-1,bisect.bisect(tt,t))])
    for (e,low),cs in o.casts.items():
        if e!=241814: continue
        B=[(t,p) for t,b,p in cs if b and 'caster_x' in p]; ints=[t for t,g,p in o.kick if p['victim_guid']==low and p['result']=='interrupted']
        for (a,p),(b,q) in zip(B,B[1:]):
            if b-a>14 or min(dd(a,p),dd(b,q))<10: continue
            i=[t for t in ints if a<=t<=a+2.7]; Z.append(('int' if i else 'fin',round(b-(i[0] if i else a+2.5),1),round(math.hypot(q['caster_x']-p['caster_x'],q['caster_y']-p['caster_y']),1),round(p['nearest_yd'])))
for w in('fin','int'): z=[a for a in Z if a[0]==w]; print(w,len(z),'walked',med([a[2] for a in z]),'free',med([a[1] for a in z]),sorted(a[1:] for a in z)[::max(1,len(z)//60)])
