import sqlite3,sys,json,re
DB='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/zaz.sqlite'
if '--zay' in sys.argv: sys.argv.remove('--zay'); DB=DB.replace('zaz','zay')
c=sqlite3.connect('file:'+DB+'?mode=ro',uri=True)
bots={g:(n,cl) for g,n,cl in c.execute('select guid,name,class from bot')}
CL={1:'War',2:'Pal',4:'Rog',5:'Pri',6:'DK',7:'Sha',10:'Monk',11:'Dru',12:'DH'}
def keys():
    r={}
    for t,i,p in c.execute("select t,instance_id,payload from event_row where subsystem='Group' and feature='run' and type='keystone' order by t"):
        p=json.loads(p)
        if p['result']=='running': r.setdefault('a'+chr(96+p['instance_id']),(p['instance_id'],t))
    return r
K=keys()
def nm(g):
    n,cl=bots.get(g,(str(g),0)); return CL.get(cl,'?')
units={u:(e,n,l) for u,e,n,l in c.execute('select id,entry,name,low from unit')}
def members(i,t0):
    return [g for g, in c.execute("select distinct guid from member_sample where instance_id=? and t between ? and ?",(i,t0+60000,t0+70000))]
def short(p,n=400):
    d=json.loads(p)
    for k in('group','instance_id','party'): d.pop(k,None)
    return ' '.join(f"{k}={round(v,1) if isinstance(v,float) else v}" for k,v in d.items() if v not in('',None))[:n]
if __name__=='__main__':
    if len(sys.argv)<4: print(K); sys.exit()
    k,a,b=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); pat=re.compile(sys.argv[4] if len(sys.argv)>4 else 'ev')
    who=sys.argv[5].split(',') if len(sys.argv)>5 else None
    i,t0=K[k]; A=t0+int(a*1000);B=t0+int(b*1000); ms=members(i,t0); q=','.join(map(str,ms)); out=[]
    for t,g,s,f,ty,p in c.execute(f"select t,guid,subsystem,feature,type,payload from event_row where t between ? and ? and (guid in ({q}) or instance_id=?)",(A,B,i)):
        kd=f'{s}.{f}.{ty}'
        if pat.search(kd): out.append((t,nm(g) if g else '-',kd+' '+short(p)))
    if pat.search('taken'):
        for t,g,s,sp,o,d,ab,hp,mx,kl,own,x,y in c.execute(f"select t,guid,source,spell,outcome,health_removed,absorbed,hp,max_hp,killed,own_absorbed,x,y from damage_taken where t between ? and ? and guid in ({q})",(A,B)):
            u=units.get(s,(0,'?',0)); out.append((t,nm(g),f"TAKEN {u[1]}#{u[2]} sp={sp} {o or ''} -{d/mx*100:.0f}% abs={(ab or 0)/mx*100:.0f}% hp={hp/mx*100:.0f}% max={mx} at {x/100:.1f},{y/100:.1f}"+(' KILLED' if kl else '')))
    if pat.search('HEAL'):
        for t,g,sp,tg,am,ef,h,m in c.execute(f"select t,guid,spell,target,amount,effective,target_hp,target_max_hp from heal_done where t between ? and ? and guid in ({q})",(A,B)):
            u=units.get(tg,(0,str(tg),0)); 
            if m and ef and ef/m>.02: out.append((t,nm(g),f"HEAL sp={sp} {u[1]} +{ef/m*100:.0f}% (raw {am/m*100:.0f}) hp={(h or 0)/m*100:.0f}%"))
    out.sort(key=lambda r:r[0])
    for t,w,l in out:
        if who and w not in who: continue
        print(f'{(t-t0)/1000:8.2f} {w:4} {l}')
