"""Hits of each Feral cast against the creatures the party strikes within 2 s (alive), both sides, first stand 0-40 s."""
import pickle,collections as C,statistics as st
from tl import N,ST
R=pickle.load(open('refa.pkl','rb'))['26582959']
DM={'Swipe':{106785},'PW':{285381},'Rav':{441591},'FB':{391710},'Rake':{1822}}
def run(name,S,D,PD,out,det=None):
    for t,x in S:
        if not 0<=t<40 or x not in DM: continue
        ids=set(DM[x]); 
        h={d[2] for d in D if d[1] in ids and -.05<=d[0]-t<.75 and not d[4]}
        al={d[1] for d in PD if abs(d[0]-t)<=2}
        out[x].append((len(h),len(al)))
        if det is not None: det.append((name,round(t,1),x,len(h),len(al)))
def pr(lab,out):
    print(lab,' | '.join('%s n=%d hits %.1f of %.1f zero %d'%(x,len(v),st.mean(a for a,b in v),st.mean(b for a,b in v),sum(a==0 for a,b in v)) for x,v in out.items()))
if __name__=='__main__':
    o=C.defaultdict(list);t0=31
    S=[(c[0]-t0,N.get(c[3],'')) for c in R['casts'] if c[1]==2 and c[2]=='cast']
    run('ref',S,[(d[0]-t0,d[2],d[3],d[4],d[5]) for d in R['damage'] if d[1]==2],[(d[0]-t0,d[3]) for d in R['damage']],o); pr('ref',o)
    import sys
    for f,sts in (('our3.pkl',ST),):
        o=C.defaultdict(list);det=[]
        for k in pickle.load(open(f,'rb')).values():
            g=[g for g,s in k['members'].items() if s=='Feral'][0]; t0=ST.get(k['name'],35)
            dd=[(q-t0,gg,d) for q,gg,ty,x,y,d in k['rows'] if ty=='damage.done' and d['target_entry']]
            S=[(q-d.get('read_ms',300)/1000-t0,N.get(d['spell'],'')) for q,gg,ty,x,y,d in k['rows'] if gg==g and ty in('rotation.cast_verified','rotation.cast_unverified')]
            run(k['name'],S,[(t,d['spell'],d['target_guid'],d['amount'],d['kind']=='periodic') for t,gg,d in dd if gg==g],[(t,d['target_guid']) for t,gg,d in dd],o,det)
        pr('ours',o)
        for r in det:
            if r[2]=='Swipe' : print(r[0],r[1],r[3],'/',r[4],end='; ')
