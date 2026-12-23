"""brings.py: each overlap of a pack: its chain, whether it was brought to the fight ("brings_one"), the creatures drawn, their route pulls, the ways"""
import pickle,json,lib,math,bisect
S=lib.load('S.pkl')
for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'/tmp/i1903rm/rg/{k}.pkl','rb')); ev=[e for e in P['ev'] if e[2]=='pull']; s=S['rg'+k]; T=s.s['pos']['Blood']; tt=[x[0] for x in T]
    at=lambda t:T[max(0,bisect.bisect(tt,t)-1)][1:]
    for n,e in enumerate(ev):
        if e[3]=='leftover' and e[4]['result']=='overlap' and not e[4]['boss']:
            t=e[0]; al=len(s.alive.get(int(t),())) if t<s.n else 0
            nx=[x for x in ev[n:n+400] if x[0]<=t+40]
            def f(ty,r): return next((x for x in nx if x[3]==ty and x[4].get('result')==r),None)
            b,o,st,p,d=f('chain','begin'),f('chain','brings_one'),f('chain','stand'),f('walk_plan','planned'),f('capacity','decide')
            t1=st[0] if st else t+10
            print('%s %5.0f alive %2d + %d at %3.0f yd: pull %s %-10s %-22s legs %s capacity pulls %-12s %s way %4.1f s, stand %3.0f yd away'%(k,t,al,e[4]['beside'],e[4]['beside_yd'],e[4]['route_pull'],'brought' if o else 'gather','chain %s added %s'%(b[4]['chain'],b[4]['added']) if b else '-',p[4]['legs'] if p else '-',d[4]['route_pulls'] if d and d[0]<t+2 else '-',('stand '+str(st[4]['kind'])) if st else '-',t1-t,math.dist(at(t),(st[4]['x'],st[4]['y'])) if st else -1))
