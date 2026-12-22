"""what HealingSeen learns: from the record, and from the replays with the merged rows and with the change"""
import sys; sys.path.insert(0,'/tmp/fs')
import pickle,collections,statistics as st,ev,sim
def q(v): v=sorted(v); return f"n {len(v)} median {v[len(v)//2]/1e3:.0f} p90 {v[int(len(v)*.9)]/1e3:.0f} max {v[-1]/1e3:.0f}" if v else 'none'
if __name__=='__main__':
    O=pickle.load(open('/tmp/fs/both.pkl','rb')); G=ev.G
    pk=[];lm=[]
    for g in G:
        n=int(min(g['first'] or g['n'],g['n']))
        R=[[0,0,100.] for _ in range(n+2)]; 
        for m in g['role']:
            for t,a in g['loss'][m]:
                if t<n: R[int(t)][1]+=a
            for t,a,x in g['other'][m]:
                if t<n: R[int(t)][0 if x else 1]+=a if x else -a
        for h in g['eff']:
            if 0<=h[0]<n: R[int(h[0])][0 if h[1]!=g['h'] else 1]+=h[3] if h[1]!=g['h'] else -h[3]
        o=next(b for b in O if b['heals'] is g['eff'] or (b['h']==g['h'] and len(b['heals'])==len(g['eff']) and b['n']==g['n'])); import bisect
        for s in range(n):
            v=[]
            for m in g['role']:
                z=o['hp'].get(m,[]); i=bisect.bisect_right(z,(s+1,9))-1; v.append(z[i][1] if i>=0 else 1.)
            R[s][2]=100*sum(v)/5
        p,l=sim.seen(R[:n]); pk.append(p); 
        if l>0: lm.append(l)
    print('record, gathers of 7 and more: best 20 s',q(pk),'| limit',q(lm))
    r=ev.table([('/tmp/fs/264_base.dsl','role',{'F':False}),('/tmp/fs/264_base.dsl','role',{}),('/tmp/fs/264_ns.dsl','role',{})],loads=(300,400,500),seeds=12,show=False)
    for k,v in r.items(): print(k,'best 20 s',q([x[8][0] for x in v]),'| limit',q([x[8][1] for x in v if x[8][1]>0]))
