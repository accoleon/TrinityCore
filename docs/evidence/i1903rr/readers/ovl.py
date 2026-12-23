"""ovl.py: each pull brought to a fight with six or more creatures alive: the tank's way, the new stand, party damage per second before and after"""
import pickle,json,lib,math,bisect
S=lib.load('S.pkl')
for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'/tmp/i1903rm/rg/{k}.pkl','rb')); ev=P['ev']; s=S['rg'+k]; T=s.s['pos']['Blood']; tt=[x[0] for x in T]
    at=lambda t:T[max(0,bisect.bisect(tt,t)-1)][1:]
    dm=lambda a,b,q=None:sum(s.dmg[m].get(i,0) for m in(q or('Blood','Arms','Subtlety','Elemental','Holy')) for i in range(int(a),int(b)))/max(1,int(b)-int(a))/1e6
    for e in ev:
        if e[2]=='pull' and e[3]=='leftover' and e[4]['result']=='overlap':
            t=e[0]; n=len(s.alive.get(int(t),())) if t<s.n else 0
            if n<6: continue
            sp=next((x[4] for x in ev if x[0]>=t-.1 and x[2]=='pull' and x[3]=='hold_spot' and x[4].get('result')=='clear'),None)
            st=next(((x[0],x[4]) for x in ev if x[0]>t and x[2]=='pull' and x[3]=='chain' and x[4].get('result')=='stand'),None)
            if not st: continue
            far=max(math.dist(at(t),at(i)) for i in range(int(t),int(st[0])+1))
            a=st[0]
            print('%s %4.0f alive %2d beside %2d at %3.0f yd | tank goes out %3.0f yd, stand %3.0f yd from the last after %4.1f s, planned spot %s | M/s 10 s before %.1f, on the way %.1f, 15 s from the stand %.1f'%(k,t,n,e[4]['beside'],e[4]['beside_yd'],far,math.dist(at(t),(st[1]['x'],st[1]['y'])),a-t,'%3.0f yd'%math.dist(at(t),(sp['spot_x'],sp['spot_y'])) if sp else '-',dm(t-10,t),dm(t,a),dm(a,a+15)))
