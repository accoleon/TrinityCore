"""Frantic Frenzy, Dreadful Wound, Rake, Rip per target: direct hits, ticks and their spacing. Both sides, first stand."""
import pickle,collections as C,statistics as st
from tl import N,ST
R=pickle.load(open('refa.pkl','rb'))['26582959']
def one(lab,S,D):
    ff=[t for t,s in S if s==1243807 and -5<t<30]
    if ff:
        t0=ff[0]; d=[x for x in D if x[1]==1244079 and t0-.2<x[0]<t0+16]
        dr=[x for x in d if not x[4]]; tk=[x for x in d if x[4]]; tg=C.Counter(x[2] for x in dr); tt=C.defaultdict(list)
        for x in tk: tt[x[2]].append(round(x[0]-t0,2))
        print(lab,'FF direct %d on %d targets, %s a target; ticks %d on %d, last %.1f s; direct mean %.0fk tick mean %.0fk'%(len(dr),len(tg),dict(C.Counter(tg.values())),len(tk),len(tt),max([x[0]-t0 for x in tk] or [0]),st.mean(x[3] for x in dr)/1e3 if dr else 0,st.mean(x[3] for x in tk)/1e3 if tk else 0))
        for k in list(tt)[:2]: print('     ',tt[k])
    for sp,n in ((441812,'DW'),(155722,'Rake'),(1079,'Rip')):
        tt=C.defaultdict(list)
        for x in D:
            if x[1]==sp and 0<=x[0]<40: tt[x[2]].append(x[0])
        gap=[b-a for v in tt.values() for a,b in zip(v,v[1:]) if b-a<3]
        print('   %s targets %d ticks %d median spacing %.2f'%(n,len(tt),sum(map(len,tt.values())),st.median(gap) if gap else 0),end='')
    print()
t0=31
one('ref',[(c[0]-t0,c[3]) for c in R['casts'] if c[1]==2 and c[2]=='cast'],[(d[0]-t0,d[2],d[3],d[4],d[5]) for d in R['damage'] if d[1]==2])
for k in pickle.load(open('our3.pkl','rb')).values():
    g=[g for g,s in k['members'].items() if s=='Feral'][0]; t0=ST.get(k['name'],35)
    one(k['name'],[(q-d.get('read_ms',300)/1000-t0,d['spell']) for q,gg,ty,x,y,d in k['rows'] if gg==g and ty in('rotation.cast_verified','rotation.cast_unverified')],
        [(q-t0,d['spell'],d['target_guid'],d['amount'],d['kind']=='periodic') for q,gg,ty,x,y,d in k['rows'] if gg==g and ty=='damage.done' and d['target_entry']])
