"""picks2.py: single-target strikes of dealers and tank, both sides, with 3+ creatures alive -> picks2.pkl rows (side,spec,spell,t,target,{creature:(entry,left,full)})"""
import lib,collections as C,statistics as st,pickle,bisect
S=lib.load('S.pkl'); T=pickle.load(open('ctgt.pkl','rb'))
ST={'Arms':{12294,281000,7384,1269383,1464,260798,163201},'Subtlety':{196819,53,185438,441776,426591,280719},'Elemental':{51505,188196,117014,285452},'Blood':{49998,206930,433895,195182}}
def build(k):
    s=S[k]; tot=C.Counter(); D=C.defaultdict(list)
    for x in s.s['d']: tot[x[5]]+=x[3]; D[x[5]].append((x[0],x[3]))
    cum={g:([t for t,_ in v],[0]) for g,v in D.items()}
    for g,v in D.items():
        for t,a in v: cum[g][1].append(cum[g][1][-1]+a)
    left=lambda g,t:tot[g]-cum[g][1][bisect.bisect_left(cum[g][0],t)]
    ev=[]
    if k in T: ev=[(t,q,sp,g) for t,q,sp,g,e in T[k] if sp in ST.get(q,())]
    else:
        by=C.defaultdict(dict)
        for x in s.s['d']:
            if x[2] in ST.get(x[1],()) and x[8]==0:
                a=x[3]/(2 if x[4] else 1); w=by[x[1],x[2],round(x[0]*3)]; w[x[5]]=max(w.get(x[5],(0,0)),(a,x[0]))
        for (q,sp,_),w in by.items():
            g=max(w,key=lambda h:w[h][0]); ev.append((w[g][1],q,sp,g))
    R=[]
    for t,q,sp,g in sorted(ev):
        i=int(t)
        if i>=s.n or s.inboss[i]: continue
        al=[h for h in s.alive.get(i,()) if tot[h]>1e6 and h in s.kill]
        if g in al and len(al)>=3: R.append((k,q,sp,t,g,{h:(s.ent[h],left(h,t),tot[h]) for h in al}))
    return R
A={k:build(k) for k in S}; pickle.dump(A,open('picks2.pkl','wb'),-1)
G={'log24':['26968381'],'log21':['22980036'],'rg20':[k for k in S if k[:3]=='rga'],'rg24':[k for k in S if k[:3]=='rgb']}
if __name__=='__main__':
    for n,ks in G.items():
        for q in ST:
            r=[x for k in ks for x in A[k] if x[1]==q]; sh=[x[5][x[4]][1]/max(v[1] for v in x[5].values()) for x in r]
            print(n,q,len(r),'on the healthiest %.2f (chance %.2f) health/most %.2f (all alive %.2f)'%(sum(y>.999 for y in sh)/len(r),st.mean(1/len(x[5]) for x in r),st.mean(sh),st.mean(st.mean(v[1] for v in x[5].values())/max(v[1] for v in x[5].values()) for x in r)))
    for n,ks in G.items():
        e=C.Counter();o=C.Counter()
        for k in ks:
            for x in A[k]:
                if x[1]=='Blood': continue
                o[x[5][x[4]][0]]+=1
                for h,(en,m,f) in x[5].items(): e[en]+=1/len(x[5])
        print(n,' '.join('%d:%.1f(%d)'%(q%10000,o[q]/v,v) for q,v in sorted(e.items(),key=lambda y:-y[1]) if v>8))
