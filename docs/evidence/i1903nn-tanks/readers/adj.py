# Guardian damage of the wave with each Mangle over the first of one Gorestained Claws taken back to half: the new row's effect
from split import *
import sqlite3,statistics as st
b="/tmp/nn/w/nn"; O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
for run in("24953478","23351536","23320902"):
    R=refside(run); S=set(R['members'].values()); N=R['names']; a=stack0(R['hits']); rm=next(g for g,s in R['members'].items() if s=="Druid-Guardian"); L=sum(h[3] for h in R['hits'] if h[1]==rm and a<=h[0]<a+60)/6e4; old=[];new=[];ma=[]
    lm=[h[3] for h in R['hits'] if h[1]==rm and a<=h[0]<a+60 and not h[6] and nm(h[2],N)=='Mangle']
    for o in O:
        if set(o['members'].values())!=S: continue
        m=next(g for g,s in o['members'].items() if s=="Druid-Guardian"); a=stack0(o['hits']); ev=[((t-o['start'])/1000,w) for t,w in db.execute("select t,what from member_aura where guid=? and spell=1301286 order by t",(m,))]
        iv=[];on=None
        for t,w in ev:
            if w==0: on=t
            elif w==2 and on is not None: iv.append((on,t)); on=None
        if on is not None: iv.append((on,1e9))
        used=set(); tot=0; cut=0
        for h in o['hits']:
            if h[1]!=m: continue
            v=h[3]
            if nm(h[2])=='Mangle':
                k=next((i for i,(x,y) in enumerate(iv) if x<=h[0]<=y),None)
                if k is not None:
                    first=next((u for u in used if u[0]==k),None)
                    if first is None: used.add((k,h[0]))
                    elif h[0]-first[1]>.1: v=h[3]/2
                if a<=h[0]<a+60 and not h[6]: ma.append(v)
            if a<=h[0]<a+60: tot+=h[3]; cut+=v
        old.append(tot/6e4); new.append(cut/6e4)
    print(run,'log %.0f; wave median %.0f ratio %.2f; with the buff spent by its Mangle at most %.0f ratio %.2f; Mangle non-critical %.1f k, log %.1f k, ratio %.2f'%(L,st.median(old),st.median(old)/L,st.median(new),st.median(new)/L,st.mean(ma)/1e3,st.mean(lm)/1e3,st.mean(ma)/st.mean(lm)))
