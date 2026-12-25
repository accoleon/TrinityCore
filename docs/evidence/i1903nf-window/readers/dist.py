_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
import math,bisect
O=m.Ours("/tmp/nf/win.sqlite")
def tr(g,a,b): return [(t,x,y) for t,x,y in O.q("select t,x,y from event_row where guid=? and t between ? and ? and x is not null and x!=0 order by t",g,a,b)]
def at(L,t):
    i=bisect.bisect([z[0] for z in L],t); c=[L[j] for j in (i-1,i) if 0<=j<len(L)]; return min(c,key=lambda z:abs(z[0]-t))
for k in "aa ae ai ab af aj ac ag ak ad ah al".split():
    P=O.parties(20,{k})[0]; S=P.start; T=P.tank(); W=[t for t,p in O.q(f"select t,payload from event_row where guid in ({','.join(map(str,P.members))}) and type='burst_window' and payload like '%opened%' order by t")][0]
    A=tr(T,W-5000,W+20000)
    for g,x in P.members.items():
        if g==T or x["role"]=="healer": continue
        L=tr(g,W-5000,W+20000)
        ds=[]
        for s in (0,1,2,3,4,6,8,10,12,15):
            a,b=at(A,W+s*1000),at(L,W+s*1000); ds.append(round(math.hypot(a[1]-b[1],a[2]-b[2])))
        tg=[(round((t-W)/1000,1),d["target"],d["state"]) for t,p in O.q("select t,payload from event_row where guid=? and type='order' and payload like '%\"kind\":\"target\"%' and payload like '%\"state\":\"issued\"%' and t between ? and ? order by t",g,W-3000,W+15000) for d in [json.loads(p)]]
        print(k,x["spec_id"],"yd from the tank at 0 1 2 3 4 6 8 10 12 15 s after the opening",ds,"target orders",tg)
