"""An Astral Shift gate over the whole runs, not the deaths alone: every logged Astral Shift's 12 s are walked again with the gate's own
casts (merged hit sizes, logged heals, overheal fills first), so a hit the logged cast covered and the gate leaves open shows as a new death."""
import sys
from replay import *
def walk(d,S,a0,a1,pot=None):
    L=d['L']; ev=sorted([(a,1,q) for a,q in d['hits'] if a0<=a<=a1]+[(a,0,q) for a,q in d['heals'] if a0<=a<=a1],key=lambda e:e[0]); gain=0; lo=1; used=False
    for i,(a,ty,q) in enumerate(ev):
        mx=q['max_hp'] if ty else q['target_max_hp']
        if ty:
            n=newsize(q,{'t':0}); mel=q['spell']==0 and RAW.get(q['source']) and q['source']!='The Hoardmonger'
            if ('108271' in (q.get('taken_auras') or '')) if mel else any(0<=a-b<=12000 for b in L): n/=.6
            if any(0<=a-b<=12000 for b in S): n*=.6
            gain+=q['damage']-(n-min(n,q['absorbed'])); hp=q['hp']+gain
            if hp>mx: gain-=hp-mx; hp=mx
            if pot and not used and 0<hp<=mx*.5 and sum(newsize(z,{'t':0})-z['absorbed'] for b,t2,z in ev[i+1:] if t2 and a+300<b<=a+3000)>=hp: gain+=547000; used=True
        else: old=q['target_hp']; gain=min(mx-old,gain+q['overheal']) if gain<0 else min(gain,mx-old); hp=old+gain
        lo=min(lo,hp/mx)
        if hp<=0: return a,lo
    return None,lo
if __name__=='__main__':
    for nm,F in (('dd df dg dn','hd.pkl'),('dj (held out)','hd_dj.pkl')):
        DD=pickle.load(open(F,'rb'))
        for d in DD: d['L']=[a for a,q in d['as_']]
        print('==',nm,'parties',len(DD),'healer deaths',sum(len(d['deaths']) for d in DD))
        for name,ah,sh in (('logged',0,0),('1500 ms 50%',1500,.5),('2500 ms 50%',2500,.5),('2500 ms 65%',2500,.65),('2500 ms 80%',2500,.8),('none',0,9)):
            new=newp=0; low=0
            for d in DD:
                S=d['L'] if name=='logged' else [] if name=='none' else shifts(d,False,ahead=ah,share=sh)
                for a in d['L']:
                    if any(a-1000<=t<=a+13000 for t in d['deaths']): continue
                    k,lo=walk(d,S,a,a+13000); new+=bool(k); low+=lo<.2; newp+=bool(walk(d,S,a,a+13000,1)[0])
            print(f'{name:14s} new deaths inside a logged Astral Shift: {new}, with the potion {newp}; lowest under 20%: {low}',flush=True)
