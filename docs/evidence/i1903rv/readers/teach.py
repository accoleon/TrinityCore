"""teach.py: the curve as the change teaches it (every second of a stand, not only those with the creatures on the tank), kept per key as the server keeps it (120 s a count, the seed curve as prior), and the kill seconds it gives the recorded gathers beside those they took"""
from plib import *
from gap import S,tot,deadset
from hold import al
from majors import uses
import json,sqlite3,statistics as st
L=lib(); FT=pickle.load(open('fits.pkl','rb')); SP=('Blood','Holy','Arms','Elemental','Subtlety'); H=lambda x:-math.log1p(-min(x,.9999))
def near(k):
    """seconds the draw of the fight is over: from the recorded stand (or 4 s after the first blow of a lone pack) until the number alive grows by two"""
    s=S[k]; o=[False]*(s.n+1); on=False; since=0
    for i in range(1,s.n):
        a,b=al[k][i-1],al[k][i]
        if not b: on=False; since=0; continue
        if b>a or not a: on=False; since=0
        since+=1
        if since>4: on=True
        o[i]=on
    return o
def lustwin(k):
    db=sqlite3.connect(f'file:{k[:2]}.sqlite?immutable=1',uri=True); s=S[k]
    return []
def taught(k):
    """[(second, count, damage over the seed over the majors' factor)]"""
    s=S[k]; o=near(k); D=deadset(s); seed=FT[k][2]; run=[0]*(s.n+40)
    for q,x,d in(('Arms',107574,20),('Elemental',114050,18),('Subtlety',121471,20)):
        for t in uses(s,q,x):
            for i in range(int(t),min(s.n,int(t)+d)): run[i]+=1
    share={'Blood':.13,'Holy':.03,'Arms':.297,'Elemental':.464,'Subtlety':.078}
    for i in range(s.n):
        n=al[k][i]
        if not n or not o[i] or 'Blood' in D[i]: continue
        live=1-sum(1 for q in D[i])*.2
        yield i,n,sum(s.dmg[q].get(i,0) for q in SP)/(seed*max(.2,live)*(1+.5*run[i]/3)/(1+.5*.34))
def fitat(V,t,cap=120):
    d=C.Counter(); w=C.Counter()
    for i,n,y in V:
        if i>t: break
        d[n]+=y; w[n]+=1
        if w[n]>cap: d[n]*=cap/w[n]; w[n]=cap
    X=[(1,2.,20),(8,2*8**.45,20)]+[(n,d[n]/w[n],w[n]) for n in w if d[n]>0]
    sw=sx=sy=sxx=sxy=0
    for n,y,c in X: x,z=math.log(n),math.log(y); sw+=c; sx+=c*x; sy+=c*z; sxx+=c*x*x; sxy+=c*x*z
    a=(sw*sxy-sx*sy)/(sw*sxx-sx*sx); return math.exp((sy-a*sx)/sw),min(1.,a)
if __name__=='__main__':
    from whole import ents
    A=C.defaultdict(list); G=[]
    for k in sorted(FT):
        V=list(taught(k)); lv=F['LV'][k]; op=None
        print(k,'end of the key: recorded %.2f n^%.2f, taught by all seconds of the stand %.2f n^%.2f'%(*FT[k][0][-1][1:3],*fitat(V,1e9)))
        db=sqlite3.connect(f'file:{k[:2]}.sqlite?immutable=1',uri=True)
        for t,p in db.execute("select t,payload from event where run_id=2 and feature='pull' and type='capacity' and t between ? and ? order by t",(S[k].s['start']-60000,S[k].s['start']+3700000)):
            p=json.loads(p)
            if p.get('instance_id')!=S[k].s['inst']: continue
            x=(t-S[k].s['start'])/1000
            if p['result']=='decide': op=(x,p)
            elif p['result']=='outcome' and op and p['outcome']=='kill':
                x0,d=op; op=None
                if d['beside'] or not d['route_pulls']: continue
                es=[ents(n) for n in sorted({int(u.split('.')[0]) for u in d['route_pulls'].split(',')})]
                if not all(es) or sum(map(len,es))!=d['chosen']: continue
                ts=[T(lv,e,pack=i+1) for i,q in enumerate(es) for e in q]; seed=d['d1']/d['damage_mult']; m,a=fitat(V,x0)
                o=project(L,k,d,ts,d['proj_draw_s'],lust=d['lust']); e=dict(d); e['d1']=seed*m; e['aoe_exp']=a; n=project(L,k,e,ts,d['proj_draw_s'],lust=d['lust'])
                b='1-5' if len(ts)<6 else '6-11' if len(ts)<12 else '12+'
                A[lv,b].append((p['fight_s'],o['kill'],n['kill'],o['x'],n['x'],p.get('member_died')))
    for q in sorted(A):
        v=A[q]; print('+%d gathers of %s creatures'%q,len(v),'took over projected: now %.2f, taught by all seconds %.2f'%(sum(x[0] for x in v)/sum(x[1] for x in v),sum(x[0] for x in v)/sum(x[2] for x in v)),'median %.2f, %.2f'%(st.median(x[0]/x[1] for x in v),st.median(x[0]/x[2] for x in v)),'chance added up %.2f -> %.2f'%(sum(H(x[3]) for x in v),sum(H(x[4]) for x in v)))
