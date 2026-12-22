"""Where a Feral's 40 seconds after the first stand go, party by party: global cooldowns by kind, gaps by cause, creatures struck.
gcd.py  -> reference, party run 3 (without i1903gs) and i1903hc waves 1-3"""
import pickle,sys,collections as C,statistics as st
from tl import N,ST
OFFG={'TF','INC','kick','Bark','SI','TRINK','Prowl','HotW','Dash'}
FIN={'FB','Rav','PW','Rip'};BLD={'Rake','Swipe','Shred'};FORM={'BEAR','CAT','FR'}
SETS={'our3':ST,'hc3':dict(ja=39.1,jb=32.6,jc=34.3,jd=34.9,je=27.3,jf=33.3),'hc4':dict(ja=88,jb=83.9,jc=84,jd=23.1,je=81.5,jf=24.4),'hc5':dict(ja=24.7,jb=23,jc=31.3,jd=24.9,je=22.9,jf=23.6)}
if __name__=='__main__' and len(sys.argv)>2: SETS={sys.argv[1]:eval(sys.argv[2])}
KEY=['fin','FB','Rav','PW','bld','Rake','Swipe','form','heal','oth','gap','ground','empty','struck','M/s','k/tgt']
def row(name,S,D,PD,hz,lo=0,hi=40):
    c=C.Counter(x for t,x in S if lo<=t<hi)
    g=sorted((t,x) for t,x in S if x not in OFFG and lo-2<=t<=hi+1)
    gap=ground=0
    for a,b in zip(g,g[1:]):
        e=b[0]-a[0]-1.0
        if e>.35 and lo<=a[0]<hi:
            gap+=e
            if any(a[0]+.5<=t<=b[0] for t in hz): ground+=e
    empty=sum(1 for t,x in S if lo<=t<hi and x in('Swipe','PW') and len({d[2] for d in D if d[1] in(106785,285381) and -.05<=d[0]-t<.75})<=2)
    n=st.mean(len({d[2] for d in D if q<=d[0]<q+3}) for q in range(lo,hi-2)); m=sum(d[3] for d in D if lo<=d[0]<hi)/1e6/(hi-lo)
    v=dict(fin=sum(c[x] for x in FIN),bld=sum(c[x] for x in BLD),form=sum(c[x] for x in FORM),heal=c['RemC']+c['MotW'],oth=c['Soothe']+c['Frantic'],gap=gap,ground=ground,empty=empty,struck=n,**{'M/s':m,'k/tgt':m*1000/max(n,.1)},**{x:c[x] for x in('FB','Rav','PW','Rake','Swipe')})
    return v
def table(lab,rs,each=True):
    if each:
        for n,v in rs: print('%-8s'%n,' '.join('%6.1f'%v[k] if k!='M/s' else '%6.2f'%v[k] for k in KEY))
    if len(rs)>1: print('%-8s'%lab,' '.join('%6.2f'%st.median(v[k] for _,v in rs) for k in KEY),'  median of',len(rs))
def ours(f,ST):
    out=[]
    for k in pickle.load(open(f+'.pkl','rb')).values():
        if k['name'] not in ST: continue
        g=[g for g,s in k['members'].items() if s=='Feral'][0]; t0=ST[k['name']]
        S=[];D=[];PD=[];hz=[]
        for q,gg,ty,x,y,d in k['rows']:
            t=q-t0
            if not -5<t<45: continue
            if ty=='damage.done' and d['target_entry'] and gg==g: D.append((t,d['spell'],d['target_guid'],d['amount'],d['kind']=='periodic'))
            elif gg!=g: continue
            elif ty in('rotation.cast_verified','rotation.cast_unverified') and d.get('why')!='cancelled_by_core': S.append((t-d.get('read_ms',300)/1000,N.get(d['spell'],str(d['spell']))))
            elif ty=='avoid.hazard' and d.get('what')=='ground': hz.append(t)
        out.append((k['name'],row(k['name'],S,D,PD,hz)))
    return out
if __name__=='__main__':
    print('%-8s'%'',' '.join('%6s'%k for k in KEY))
    R=pickle.load(open('refa.pkl','rb'))['26582959']; t0=31
    table('ref',[('ref',row('ref',[(c[0]-t0,N.get(c[3],str(c[3]))) for c in R['casts'] if c[1]==2 and c[2]=='cast' and c[3] in N and c[3]!=93985],[(d[0]-t0,d[2],d[3],d[4],d[5]) for d in R['damage'] if d[1]==2],[],[]))])
    for f,s in SETS.items():
        table(f,ours(f,s)); print()
