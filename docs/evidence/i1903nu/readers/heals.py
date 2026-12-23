# healer's completed casts in the 10 s after each strike: ours and log
import pickle,collections as C,statistics as st
P=[x for x in pickle.load(open('hoard.pkl','rb')) if x['suf'][0]=='b']
HEAL={19750,82326,85673,20473,85222,275773}
for x in P:
    h=[g for g,n,_ in x['pl'] if n.startswith('Brae')][0]
    S=[]
    for t,g,f,ty,d,_,_ in x['ev']:
        if f=='damage' and ty=='taken' and d['spell'] in(1235125,1234681) and d['kind']!='periodic' and t<=x['e'] and (not S or t-S[-1]>5000): S.append(t)
    died=[(t,g) for t,g,f,ty,d,_,_ in x['ev'] if f=='death' and ty=='died']
    for s in S:
        c=[((t-s)/1000,d['spell'],d['target'][:4]) for t,g,f,ty,d,_,_ in x['ev'] if g==h and f=='rotation' and ty=='cast_verified' and s-3000<=t<=s+10500]
        dd=[round((t-s)/1000,1) for t,g in died if g==h and s-3e3<t<s+10500]
        print(x['suf'],x['id'],round((s-x['o'])/1000),'dead' if dd else '',dd,' '.join(f"{a:+.1f}:{b}>{e}" for a,b,e in c))
