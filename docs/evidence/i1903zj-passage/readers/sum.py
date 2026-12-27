import sqlite3,json,sys,statistics as st,os
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
M={}
for k,g,n,s in c.execute('select keystone_run,guid,name,spec from keystone_member'): M.setdefault(k,[]).append((g,n[-2:],s))
P=(11000483,)
out=[]
for k,run,inst,t0 in c.execute('select id,run_id,instance_id,started_ms from keystone_run').fetchall():
    if k not in M: continue
    q=','.join(str(g) for g,_,_ in M[k])
    def cc(w,a=0): return c.execute(f"select min(b.begin_ms),max(b.end_ms),count(*) from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and b.begin_ms>=? and {w}",(run,inst,a)).fetchone()
    s=cc("u.name='Sentinel of Winter'")[1] or t0
    r=lambda t: None if t is None else round((t-s)/1000,1)
    trash="u.entry in (245139,245143,245145,245190,245146)"
    up=cc(trash+" and b.begin_x between 4640 and 4760",s)
    st_=cc(trash+" and b.begin_x between 4840 and 4915",s)
    na=cc("u.name='Loa Speaker Nanea'",s); nk=cc("u.name='Nalorakk'",s)
    ends=sorted(x for x, in c.execute(f"select b.end_ms from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and b.begin_ms>=? and {trash} and b.begin_x between 4840 and 4915 and b.end_ms<=ifnull(?,1e18)",(run,inst,s,nk[0])))
    d=[r(t) for t, in c.execute(f"select t from event_row where feature='death' and type='died' and guid in ({q}) and t>=? and t<=ifnull(?,1e18)",(s,nk[0]))]
    pas=[]
    for t,p in c.execute(f"select t,payload from event_row where feature='passage' and type in('step','end','noticed') and guid in ({q}) and t>=? order by t",(s,)): 
        j=json.loads(p); pas.append((j.get('passage'),j.get('step','NOTICED'),j.get('means'),r(t)))
    out.append(dict(k=M[k][0][1],up=(r(up[0]),up[2]),first=r(st_[0]),n=st_[2],last=r(ends[-1]) if ends else None,nanea=r(na[0]),nal=r(nk[0]),deaths=d,pas=pas))
for o in out:
    print(o['k'],*(f"{x}={o[x]}" for x in('up','first','n','last','nanea','nal','deaths')))
    if len(sys.argv)>2: print('    ',' '.join(f"{a}:{b}/{m}@{t}" for a,b,m,t in o['pas']))
for f in('first','last','nanea','nal'):
    v=[o[f] for o in out if o[f] is not None]; print(f,len(v),v and (st.median(v),min(v),max(v)))
v=[o['last']-o['first'] for o in out if o['last'] and o['first']]; print('first-last',v and st.median(v)); print('deaths',sum(len(o['deaths']) for o in out),'in',len(out))
