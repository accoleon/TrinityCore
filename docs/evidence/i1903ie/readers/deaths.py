import pickle,sys
sys.argv=['x'];exec(open('press.py').read().split("if __name__")[0].split("runs=[")[0]); 
from lib import *
src=open('press.py').read(); exec(src[src.index('def at('):src.index("if __name__")])
store=pickle.load(open('press.pkl','rb'))
thr={108280:260,98008:220,97462:200}
for k in store:
    M,loss,hp,press,inc,dead,lv,reas=store[k]
    prev=-99
    for u,g in dead:
        if u-prev<20: prev=u;continue
        prev=u
        o=[]
        for sp,(nm,cd) in CD.items():
            p=[a for a,_,q,_,_ in press if q==sp and a<=u]
            who='Resto' if sp!=97462 else 'Arms'
            wd=[a for a,gg in dead if M[gg]==who and a<u-2]
            rem=(p[-1]+cd-u) if p else -1
            if rem<=0:o.append(nm+'(ready%s)'%(', '+who+' dead %.0f'%wd[-1] if wd and u-wd[-1]<60 else ''))
            else:o.append('%s in %.0f'%(nm,rem))
        print(k[0],k[1],'%.0f %s'%(u,M[g]),'; '.join(o),'| l/low/dying/inc:',' '.join('%d:%.0f/%.0f/%d/%.0f'%((dt,)+at(store,k,u+dt)) for dt in(-12,-10,-8,-6,-4,-3,-2,-1)))
