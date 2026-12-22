"""rp.py RUN..: per party: seconds from the first chain row to route pull 5 and 12 dead (the rp rows of pull.route_pull), deaths to it and by whom, wipes."""
from common import *
import statistics as st
RP={1:'11000510,11000513',2:'11000485,11000473',3:'11000520',4:'11000527,11000506,11000522',5:'11000542,11000514,11000533,11000543,12197020',6:'11000508',7:'11000504',8:'11000528,11000500',9:'11000545',10:'11000530,11000525,11000529,11000535,11000505',11:'11000618,11000611,11000613,11000619,11000608,11000625,11000620,11000622',12:'11000594,11000603,11000600,11000601'}
RP={k:[int(x) for x in v.split(',')] for k,v in RP.items()}
def rows(P):
    K={}
    for t,g,k,p,x,y in P['ev']:
        if k=='pull.kill': K[json.loads(p)['spawn_id']]=(t-P['T0'])/1000
    o={}
    for n in(5,12):
        w=[s for q in range(1,n+1) for s in RP[q]]; miss=[s for s in w if s not in K]
        o[n]=round(max(K[s] for s in w)) if not miss else None; o[n,'miss']=len(miss)
        o[n,'own']=round(max(K[s] for s in RP[n])) if all(s in K for s in RP[n]) else None
    return o
if __name__=='__main__':
    for run in sys.argv[1:]:
        A=C.defaultdict(list)
        for (R,s),P in load(run).items():
            r=rows(P); ro=roles(P); lim=r.get(12) or 1100
            de=[(round((t-P['T0'])/1000),ro[g]) for t,g,k,p,x,y in P['ev'] if k=='death.died' and (t-P['T0'])/1000<=lim]
            lv='+20' if s[0] in 'vabcdefghijklm' else '+24'
            A[lv].append((r[5] or r[5,'own'] or 9e3,r[12] or r[12,'own'] or 9e3,len(de),sum(q=='heal' for _,q in de)))
            print(run,s,lv,'5:',r[5],r[5,'own'],'12:',r[12],r[12,'own'],'miss',r[12,'miss'],'deaths to it',len(de),de[:12])
        for lv,v in sorted(A.items()): print(run,lv,'n',len(v),'pull 5 median',st.median([x[0] for x in v]),'pull 12 median',st.median([x[1] for x in v]),'deaths',sorted(x[2] for x in v),'healer deaths',sum(x[3] for x in v))
