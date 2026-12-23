import pickle,sqlite3,json,collections as C
def gaps(E,lo,hi):
    cs=[(e[0]-e[4].get('read_ms',0)/1000,e[4]['spell'],e[4]['power_before']) for e in E if e[2:4]==('rotation','cast_verified')]
    w=[e[0] for e in E if e[2:4]==('damage','white')]
    t=0
    for (a,x,_),(b,y,p) in zip(cs,cs[1:]):
        if lo<=a<=hi and 3.5<b-a<25 and p>=80:
            n=sum(a+1<t0<b for t0 in w)/(b-a-1)
            if n>1: t+=b-a-1
    return t
for s in('aa','ac','ab','bb'):
    P=pickle.load(open(f'p/{s}.pkl','rb')); g=[k for k,v in P['mem'].items() if v=='Subtlety'][0]
    E=[e for e in P['ev'] if e[1]==g]
    w=sorted(e[0] for e in E if e[2:4]==('damage','white'))
    T=sum(min(b-a,3) for a,b in zip(w,w[1:]) if b-a<3)
    B=0;L=0
    for en in P['enc']:
        if en[2]: B+=gaps(E,en[1],en[2]); L+=en[2]-en[1]
        if en[2]: print(s,en[0][:22],round(en[2]-en[1]),'gap',round(gaps(E,en[1],en[2]),1),end=' | ')
    A=gaps(E,-1e9,1e9); print('\n',s,'swinging s',round(T),'all gaps',round(A),'boss gaps',round(B),'boss s',round(L))
q=sqlite3.connect('file:dum.sqlite?mode=ro',uri=True)
for n,g in q.execute("select distinct b.name,b.guid from bot b where b.name like 'Teth%'").fetchall():
    r=q.execute("select run_id,t,payload from event where guid=? and feature='rotation' and type='cast_verified' order by run_id,t",(g,)).fetchall()
    d=[(b[1]-a[1])/1000 for a,b in zip(r,r[1:]) if a[0]==b[0]]
    print('dummy',n,len(r),'gaps 3.5-25 s:',sum(3.5<x<25 for x in d))
