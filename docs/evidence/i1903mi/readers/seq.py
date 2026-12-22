import sqlite3,json,bisect,collections as C,statistics as st
N={77758:'T',33917:'M',8921:'F',6807:'U',204066:'B',22842:'R'}
def run(who,CA,inc,buf):
    I=lambda t:any(a<=t<=b for a,b in inc)
    g=[(t,N[a]) for t,a in CA if a in N]
    for w in(True,False):
        S=[(t,x) for t,x in g if I(t)==w]; tr=C.Counter(a[1]+b[1] for a,b in zip(S,S[1:]) if b[0]-a[0]<2500); tot=C.Counter()
        for k,v in tr.items(): tot[k[0]]+=v
        th=[b-a for a,b in zip(*(lambda v:(v,v[1:]))([t for t,x in S if x=='T'])) if b-a<15000]; ma=[b-a for a,b in zip(*(lambda v:(v,v[1:]))([t for t,x in S if x=='M'])) if b-a<20000]
        gg=[b[0]-a[0] for a,b in zip(S,S[1:]) if b[0]-a[0]<1700]
        print(who,'Inc' if w else 'out','next after', {k:' '.join('%s%.0f%%'%(y,100*tr[k+y]/tot[k]) for y in 'TMFURB' if tr[k+y]) for k in 'TMF' if tot[k]},'Thrash gap',[round(x/1000,1) for x in st.quantiles(th,n=5)] if len(th)>3 else '','Mangle gap',[round(x/1000,1) for x in st.quantiles(ma,n=5)] if len(ma)>3 else '','global',round(st.median(gg)))
        for name,on in buf.items(): 
            mm=[t for t,x in S if x==name[0]]
            if mm: print('    %s with %s: %.0f%% of %d'%(name[0],name[1:],100*sum(on(t) for t in mm)/len(mm),len(mm)))
for g in('g20','g23','g24','g25a'):
    r=sqlite3.connect(g+'.sqlite')
    def iv(ab):
        o=[];on=None
        for t,ty in r.execute("select t,type from ev where side='target:Buffs' and ab=? order by rowid",(ab,)):
            if ty=='applybuff': on=t
            elif ty=='removebuff': o.append((on or 0,t));on=None
        return o
    f=lambda ab:(lambda v:(lambda t:any(a<t-15 and t<=b+15 for a,b in v)))(iv(ab))
    run(g,r.execute("select t,ab from ev where side='source:Casts' and type='cast' order by t").fetchall(),iv(102558),{'MGore':f(93622),'MSetClaws':f(1301286),'FGalactic':f(213708),'UConduit':f(1308176)})
c=sqlite3.connect('ours.sqlite');m={a.split()[0]:int(a.split()[1]) for a in open('/home/accoleon/wowmidnight-runtime/evidence/i1903lv/win-f4.txt')}
A=[];I=[]
for q in(95,96,97,98):
    x=[(t+q*10**7,json.loads(p)['spell']) for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and type in('cast_verified','cast_unverified') and feature='rotation' order by t",(q,m['group'],m['group-end']))]
    A+=x; I+=[(t,t+33000) for t,s in x if s==102558]
run('ours',A,I,{})
