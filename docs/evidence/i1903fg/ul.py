import pickle,statistics as st,collections,sqlite3
H=pickle.load(open('/tmp/fg/hits.pkl','rb')); db=sqlite3.connect('/tmp/fg/ev.sqlite')
iv=collections.defaultdict(list)
for c,f,src in {(x[0],x[1],x[3]) for x in H if x[5]==61295}:
    a=None
    for t,ty in db.execute("select t,type from e where abil=73685 and code=? and fight=? and tgt=? and type in('applybuff','removebuff') order by t",(c,f,src)):
        if ty=='applybuff': a=t
        elif a: iv[c,f,src].append((a,t)); a=None
for sp in (61295,77472,1064):
    W=collections.defaultdict(lambda:([],[]))
    for x in H:
        if x[5]!=sp or x[6]!='heal' or x[12] or x[11]!=1: continue
        k=(x[0],x[1],x[3]); amt=x[7]+(x[8] or 0)+(x[9] or 0)
        b=x[13] is not None and '73685.' in x[13]
        r=any(abs(x[2]-t)<=60 for a,t in iv.get(k,()))   # the hit that ended the buff
        W[k][1 if (b or r) else 0].append(amt)
    for k,(n,u) in W.items():
        if len(u)>=3 and len(n)>=5: print(sp,k,'without',len(n),round(st.median(n)),'with',len(u),round(st.median(u)),'ratio %.2f mean %.2f'%(st.median(u)/st.median(n),st.mean(u)/st.mean(n)))
