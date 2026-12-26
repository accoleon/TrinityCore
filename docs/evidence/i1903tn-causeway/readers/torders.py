"""torders.py ARCHIVE.sqlite PKL...: the target orders and priority enemies of each party over the causeway."""
import sqlite3,json,pickle,sys
from cw import pack
db=sys.argv[1]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for f in sys.argv[2:]:
    d=pickle.load(open(f,'rb')); p=pack(d)
    if not p: continue
    cr,s,W=p; names=[n for n,_ in d['mem'].values()]; A,B=W[0][0][0],W[1][0][0]
    print('==',f[-8:],'A',A,'B',B,'dies',round(W[0][1]['dead']-s),round(W[1][1]['dead']-s))
    for t,ty,p,i in c.execute("select t,type,payload,instance_id from event_row where t between ? and ? and type in ('strike_order','finish_order','priority_enemy','order') order by t",(d['start']+int(s*1000)-3000,d['start']+int(W[1][1]['dead']*1000))):
        pp=json.loads(p); who=pp.get('bot') or pp.get('member')
        if (pp.get('instance_id') or i)!=d['inst'] and who not in names: continue
        if ty=='order' and (pp['kind']!='target' or pp['state']!='issued'): continue
        if ty=='order': print('   ',round((t-d['start'])/1000-s,1),'order',who[:8],pp['target'],pp['target_guid'],pp['role'],pp.get('why',''))
        else: print('   ',round((t-d['start'])/1000-s,1),ty,{k:v for k,v in pp.items() if k not in('instance_id',)})
