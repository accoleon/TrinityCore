import sys,json,math,collections as C,statistics as S
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import deaths as d
c=d.c; nm=d.nm; SUF=d.S; T=d.T
V=7.0; R=14.0; CAST=1.5; MARGIN=30.0   # yards walked before the pack
def pos(g,a,b):
    out=[]
    for t,x,y in c.execute("select t,x,y from event where run_id=3 and guid=? and t between ? and ? and map=2825 and x is not null order by t,id",(g,a,b)):
        if not out or t-out[-1][0]>=400: out.append((t,x,y))
    return out
spans=[]
for l in open('/home/accoleon/wowmidnight/stacks/active/i1903pv/tree/docs/evidence/i1903ps/tables/spans.txt').read().split('idle spans of 6 s')[1].split('\n')[1:]:
    if l: a=[x.strip() for x in l.split('|')]; spans.append((SUF[int(a[0][-1])-1],float(a[1]),float(a[2])))
stands={}
for l in open('/home/accoleon/wowmidnight/stacks/active/i1903pv/tree/docs/evidence/i1903ps/tables/cause.txt'):
    if l.startswith('+2') and '+' in l.split('|')[0][4:]:
        h,r=l.split('|',1); k=h.split(); s,n=k[2].split('+'); stands[(SUF[int(k[1])-1],int(s))]=r
rows=[]
for k,s,n in spans:
    mem={g:x[:-2] for g,x in nm.items() if x.endswith(k)}; tank=[g for g,x in mem.items() if x=='Kedrel'][0]
    P=pos(tank,T[k]+s*1000,T[k]+(s+n)*1000); W=0; Wt=0; blocks=0
    for a,b in zip(P,P[1:]):
        L=math.dist(a[1:],b[1:]); dt=(b[0]-a[0])/1000
        if L/dt>2 and L/dt<40: W+=L; Wt+=dt
    # farthest member at the beginning
    far=0
    for g in mem:
        q=pos(g,T[k]+(s-1)*1000,T[k]+(s+3)*1000)
        if q and P: far=max(far,math.dist(q[0][1:],P[0][1:]))
    ride=max(0,W-MARGIN); save=ride/V-ride/R-CAST if ride>0 else 0
    st=stands.get((k,round(s)),stands.get((k,int(s)),'')); clock=any(w in st for w in('stand: wind','stand: patrol','stand: wipe'))
    rows.append((k,s,n,W,Wt,far,save,clock,st.strip()))
if __name__=='__main__':
    print('key span walk_yd walk_s farthest_yd saved_s clock-bound')
    for r in rows:
        if r[3]>40: print(r[0],'%.0f+%.0f %.0f yd %.0f s far %.0f save %.1f %s'%(r[1],r[2],r[3],r[4],r[5],r[6],'CLOCK' if r[7] else ''))
    for k in SUF:
        x=[r for r in rows if r[0]==k and r[6]>=2]
        print(k,'walks saved >=2 s:',len(x),'| sum all %.0f'%sum(r[6] for r in x),'| without clock-bound stands %.0f'%sum(r[6] for r in x if not r[7]),'| and party within 40 yd %.0f'%sum(r[6] for r in x if not r[7] and r[5]<=40),'| all, party within 40 %.0f'%sum(r[6] for r in x if r[5]<=40))
