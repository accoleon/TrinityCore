"""Global cooldowns of the Feral in the 40 s after the stand, both sides; Apex procs, Rip ticks, hits a cast. count.py"""
import pickle,collections as C,statistics as st,json
from tl import N,ST
R=pickle.load(open('refa.pkl','rb'))['26582959']
OFFG={'TF','INC','kick','Bark','SI','TRINK','Prowl','HotW','Dash'}
def show(name,S,D,A,dead=()):
    # S [(t,code)] from stand, D [(t,spell,target,amount,tick)], A apex applies/refreshes
    c=C.Counter(x for t,x in S if 0<=t<40)
    g=[(t,x) for t,x in S if x not in OFFG and -2<=t<=41]
    gaps=[(round(a[0],1),round(b[0]-a[0]-1,1)) for a,b in zip(g,g[1:]) if b[0]-a[0]>1.35 and 0<=a[0]<40]
    h=lambda ids:sum(1 for d in D if d[1] in ids and 0<=d[0]<40)
    am=lambda ids:sum(d[3] for d in D if d[1] in ids and 0<=d[0]<40)/1e6
    print('%-4s'%name,dict(c.most_common()))
    print('     finishers %d builders %d gaps %.1f s %s'%(c['FB']+c['Rav']+c['PW'],c['Rake']+c['Swipe']+c['Shred'],sum(x[1] for x in gaps),gaps))
    al=st.mean(len({d[2] for d in D if q<=d[0]<q+3}) for q in range(0,38))
    print('     targets struck by the Feral in 3 s %.1f; total %.1fM; Rip ticks %d apex %d; Tear %d DW %d unseenSw %d; TF aura'%(al,am({d[1] for d in D}),h({1079}),sum(0<=a<40 for a in A),h({391356}),h({441812}),h({1263908})))
    return c
f=2;t0=31
P=pickle.load(open('ez.pkl','rb'));L=P[("Rq8vjW6TXLaMwYPA",1,2)]
if __name__=='__main__':
    S=[(c[0]-t0,N.get(c[3],str(c[3]))) for c in R['casts'] if c[1]==f and c[2]=='cast' and c[3] not in(1,93985)]
    D=[(d[0]-t0,d[2],d[3],d[4],d[5]) for d in R['damage'] if d[1]==f]
    A=[(e['timestamp']-7389)/1000-t0 for e in L if e.get('abilityGameID')==391882 and e['type'] in('applybuff','refreshbuff')]
    show('ref',S,D,A)
    K=pickle.load(open('our3.pkl','rb')); tot=C.Counter()
    for k in K.values():
        g=[g for g,s in k['members'].items() if s=='Feral'][0]; t0=ST.get(k['name'],35)
        S=[];D=[];A=[]
        for q,gg,ty,x,y,d in k['rows']:
            if gg!=g: continue
            if ty in('rotation.cast_verified','rotation.cast_unverified'): S.append((q-d.get('read_ms',300)/1000-t0,N.get(d['spell'],str(d['spell']))+('?' if ty.endswith('unverified') and d['spell'] not in(2782,5215,2908) else '')))
            elif ty=='damage.done' and d['target_entry']: D.append((q-t0,d['spell'],d['target_guid'],d['amount'],d['kind']=='periodic'))
            elif ty=='metrics.aura' and d['spell']==391882 and d['what'] in('apply','refresh'): A.append(q-t0)
        tot+=show(k['name'],S,D,A)
    print({a:round(b/6,1) for a,b in tot.most_common()})
