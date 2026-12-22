"""ends.py RUN..: each way.round answer to the time the next row of the member's lane ends it: count and seconds by answer and creature, and whether that creature is a patrol; drawn: seconds until it fought the party"""
from common import *
for run in sys.argv[1:]:
    A=C.defaultdict(lambda:[0,0.0,set()])
    for (R,s),P in load(run).items():
        ro=roles(P); op={}
        for t,g,k,p,x,y in P['ev']:
            if k!='way.round': continue
            d=json.loads(p)
            if g in op:
                r,sp,pt,t0=op.pop(g); e=A[r,sp,'patrol' if pt else 'stands']; e[0]+=1; e[1]+=(t-t0)/1000; e[2].add(s)
            if d['result'] in('hold','back','round','trail','walked'): op[g]=(d['result'],d['spawn_id'],d['patrol'],t)
    print('RUN',run,'total',{r:(sum(v[0] for k,v in A.items() if k[0]==r),round(sum(v[1] for k,v in A.items() if k[0]==r))) for r in('hold','back','round','trail','walked')})
    for k,v in sorted(A.items(),key=lambda z:-z[1][1])[:14]: print('   %-7s %9d %-7s %4d times %5.0f s in %d parties'%(k[0],k[1],k[2],v[0],v[1],len(v[2])))
