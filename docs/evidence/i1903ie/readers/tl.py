"""tl.py r4|r5 party from to [kinds]: readable timeline"""
import sys
from lib import *
import lib
r,s,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
want=sys.argv[5].split(',') if len(sys.argv)>5 else 'pull.pull,pull.capacity,pull.engaged,pull.kill,pull.chain,pull.leftover,death.died,cooldown.cast,timeline.group_cooldown,pull.stand,wipe.wipe,death.revived,recovery.call,recovery.resume,pull.add,gate.called,gate.use,gate.errand,gate.done,rotation.resurrect,lead.regroup'.split(',')
drop=('group','instance_id','group_guid','guid','spawn','health','refused')
c=connect('../%s.sqlite'%r);R=2 if r=='r5' else 3;n,K=keys(c,R);t0,lv,inst=K[s]
M={g:SP[x[:4]] for g,x in n.items() if x[-2:]==s and x[:4] in SP}
q=','.join(map(str,M))
gi=None
last=None
for t,g,f,ty,p,x,y in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and t between ? and ? and (guid in ({q}) or guid is null) order by t,id",(R,t0+a*1000,t0+b*1000)):
    k=f+'.'+ty
    if k not in want: continue
    d=J(p)
    if g is None and not str(d.get('member','')+d.get('bot','')).endswith(s): continue
    o=' '.join('%s=%s'%(i,(round(v,1) if isinstance(v,float) else v)) for i,v in d.items() if i not in drop and v not in('',None,False,-1,0,{}))
    line='%s %s %s'%(k,M.get(g,'-'),o[:380])
    print('%.1f (%s) %s'%((t-t0)/1000,'%.0f,%.0f'%(x,y) if x else '',line))
