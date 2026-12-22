"""spells.py: per spell 0-40 s after the stand, damage per struck creature, hits and mean hit: reference, the stacked pack of i1903gz run 10 (base build), i1903hc wave 1 (base) and the wave of this build.
The stacked window starts with the first Feral finisher or area cast's cooldowns: at Incarnation, minus the reference's 5 s from its stand to it."""
import pickle,collections as C,statistics as st,sys
A={391710:'Rampant Ferocity',22568:'Ferocious Bite',441591:'Ravage',1079:'Rip',155722:'Rake bleed',1822:'Rake',106785:'Swipe',441812:'Dreadful Wound',285381:'Primal Wrath',391356:'Tear',1244079:'Frantic Frenzy',1243807:'Frantic Frenzy'}
R=pickle.load(open('refa.pkl','rb'))
def tab(D):
    T=C.defaultdict(lambda:[0,0]);
    for t,s,tg,a in D: n=A.get(s,s); T[n][0]+=1; T[n][1]+=a
    n=st.mean(len({d[2] for d in D if q<=d[0]<q+3}) for q in range(0,38))
    return n,T
def ours(f,S):
    out={}
    for k in pickle.load(open(f+'.pkl','rb')).values():
        g=[g for g,s in k['members'].items() if s=='Feral'][0]
        t0=S.get(k['name'])
        if t0 is None: continue
        if f=='gz10':
            i=[r[0]-r[5].get('read_ms',300)/1000 for r in k['rows'] if r[1]==g and r[2].startswith('rotation.cast_') and r[5]['spell']==102543 and r[0]>0]
            if not i: continue
            t0=i[0]-5
        D=[(r[0]-t0,r[5]['spell'],r[5]['target_guid'],r[5]['amount']) for r in k['rows'] if r[1]==g and r[2]=='damage.done' and r[5].get('target_entry') and 0<=r[0]-t0<40]
        if D: out[k['name']]=tab(D)
    return out
if __name__=='__main__':
    R=R['26582959']; ref=tab([(d[0]-31,d[2],d[3],d[4]) for d in R['damage'] if d[1]==2 and 0<=d[0]-31<40])
    HC=dict(ja=39.1,jb=32.6,jc=34.3,jd=34.9,je=27.3,jf=33.3); W=dict(ka=30.0,kb=33.3,kc=30.4,kd=30.2,ke=31.8,kf=38.6)
    cols={'reference':{'r':ref},'stacked':ours('gz10',{'ra':0,'rb':0,'rc':0,'rd':0,'rf':0}),'hc wave 1':ours('hc3',HC),'this build':ours('w1',W)}
    print('%-17s'%'creatures struck',*['%-26s'%('%s %.1f (%d)'%(c,st.median(n for n,_ in v.values()),len(v))) for c,v in cols.items()])
    names=sorted(ref[1],key=lambda n:-ref[1][n][1])
    names+=[n for n in {x for v in cols.values() for _,T in v.values() for x in T} if n not in names]
    print('thousands of damage per creature struck in 40 s | hits per creature | mean hit, thousands; medians of the parties')
    for n in names:
        o=[]
        for c,v in cols.items():
            q=[(T.get(n,[0,0])[1]/1e3/k,T.get(n,[0,0])[0]/k,T.get(n,[0,0])[1]/1e3/max(1,T.get(n,[0,0])[0])) for k,T in v.values()]
            o.append('%7.0f %6.2f %8.1f   '%tuple(st.median(x[i] for x in q) for i in range(3)))
        if float(o[0].split()[0])>=20 or max(float(x.split()[0]) for x in o)>=60: print('%-17s'%str(n)[:17],*o)
    print('%-17s'%'all',*['%7.0f %18s'%(st.median(sum(x[1] for x in T.values())/1e3/k for k,T in v.values()),'') for v in cols.values()])
