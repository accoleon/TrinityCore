import sqlite3,json,collections as C
c=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro',uri=True)
nm=dict(c.execute('select guid,name from bot')); st={}
for t,p in c.execute("select t,payload from event where run_id=3 and feature='run' and type='keystone' order by t"):
    p=json.loads(p)
    if p.get('result')=='running': st.setdefault(p['group'],t)
suf={int(g[-1]):t for g,t in st.items()}; S='aa ab ac ad ba bb bc bd'.split()
T={s:suf[i+1] for i,s in enumerate(S)}
def rows(g,a,b,cond): return [(t,f,ty,x,y,json.loads(p)) for t,f,ty,x,y,p in c.execute("select t,feature,type,x,y,payload from event where run_id=3 and guid=? and t between ? and ? and ("+cond+") order by t,id",(g,a,b))]
if __name__=='__main__':
  for t,g,x,y,p in c.execute("select t,guid,x,y,payload from event where run_id=3 and feature='death' and type='died' order by guid,t").fetchall():
    n=nm[g]; s=n[-2:]
    if s not in T or t<T[s]: continue
    R=rows(g,t,t+400000,"(feature='death' and type in('revived','died')) or feature='recovery'")
    out=[]
    for u,f,ty,xx,yy,q in R:
        if ty=='died' and u>t: out.append('DIED %.0f'%((u-t)/1000)); break
        if ty=='call': out.append('%.0f:%s%s%s rb%.0f'%((u-t)/1000,q['call'],'(wipe)' if q['wipe'] else '','(enc)' if q['encounter'] else '',q['run_back_s']))
        if ty=='revived': out.append('%.0f:REV %s'%((u-t)/1000,q['how']))
        if ty in('arrived',): out.append('%.0f:arrived after %.0f'%((u-t)/1000,q['seconds']))
        if ty=='resume': out.append('%.0f:resume wipe=%s'%((u-t)/1000,q['wipe'])); break
        if ty in('wipe_hold','relocated','bound') : out.append('%.0f:%s'%((u-t)/1000,ty)) if len(out)<14 else 0
    print(s,n[:-2],'%.0f'%((t-T[s])/1000),'(%.0f,%.0f)'%(x,y),' | '.join(out))
