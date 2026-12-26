"""pos.py LO HI STEP: positions of the five in the log (at casts) beside key xe, xf, xd (samples), one row per STEP s"""
import pickle,sqlite3,sys
lo,hi,step=map(float,sys.argv[1:4]); LEAD=8.8
o=pickle.load(open('log23351536.pkl','rb')); SP={'Guard':'BEAR','Resto':'SHAM','Subtl':'ROGU','Arcan':'MAGE','Arms':'WARR'}
P={g:SP[s[1].split('-')[-1][:5]] for g,s in o['players'].items()}
T={}
for c in o['cast']:
    if c[2] in P and c[4] is not None: T.setdefault(P[c[2]],[]).append((c[0]+LEAD,c[5]/100,-c[4]/100))
N={104:'BEAR',264:'SHAM',261:'ROGU',62:'MAGE',71:'WARR'}
c=sqlite3.connect('file:sx.sqlite?mode=ro',uri=True); K={}
for i,run,inst,st in c.execute("select id,run_id,instance_id,started_ms from keystone_run").fetchall():
    m=c.execute("select guid,name,spec from keystone_member where keystone_run=?",(i,)).fetchall()
    if m[0][1][-2:] in('xd','xe','xf'):
        K[m[0][1][-2:]]={N[s]:[((t-st)/1000,x/100,y/100) for t,x,y in c.execute("select t,x,y from member_sample where guid=? and run_id=? and t between ? and ?",(g,run,st+lo*1000-3000,st+hi*1000+3000))] for g,_,s in m}
def at(L,t,tol):
    b=min(L,key=lambda p:abs(p[0]-t),default=None)
    return f"{b[1]:.0f},{b[2]:.0f}" if b and abs(b[0]-t)<=tol else '-'
t=lo
R=('BEAR','SHAM','ROGU','MAGE','WARR')
while t<=hi:
    print(f"{t:4.0f} LOG "+' '.join(f"{at(T.get(r,[]),t,1.5):11}" for r in R)+''.join(f" | {k} "+' '.join(f"{at(K[k][r],t,1.5):11}" for r in R) for k in sys.argv[4].split(',')))
    t+=step
