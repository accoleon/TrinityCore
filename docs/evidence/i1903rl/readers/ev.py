import sqlite3,sys,json
DB='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/%s.sqlite'%sys.argv[1]; enc=int(sys.argv[2]); a,b=float(sys.argv[3]),float(sys.argv[4]); types=sys.argv[5].split(','); pat=sys.argv[6] if len(sys.argv)>6 else ''
c=sqlite3.connect(f'file:{DB}?mode=ro&immutable=1',uri=True)
t0,inst=c.execute('select opened_ms,instance_id from encounter where id=?',(enc,)).fetchone()
tag=('a' if inst<5 else 'b')+'abcd'[(inst-1)%4]
nm={g:{6:'DK',2:'HP',1:'ARM',7:'ELE',4:'SUB'}[cl] for g,n,cl in c.execute('select guid,name,class from bot') if n.endswith(tag) and len(n)>6}
for t,g,f,ty,pl in c.execute("select t,guid,feature,type,payload from event where run_id=2 and t between ? and ? and type in (%s) order by t,id"%','.join('?'*len(types)),(t0+a*1000,t0+b*1000,*types)):
    if g is not None and g not in nm: continue
    p=json.loads(pl)
    if g is None and p.get('instance',p.get('instance_id',p.get('party',inst)))!=inst and p.get('party')!=inst: continue
    s=json.dumps({k:(round(v,1) if isinstance(v,float) else v) for k,v in p.items() if v not in('',0,None,False)})
    if pat and pat not in s and pat not in nm.get(g,''): continue
    print(f"{(t-t0)/1000:7.2f} {nm.get(g,'--'):3} {f}.{ty} {s[:int(sys.argv[7]) if len(sys.argv)>7 else 700]}")
