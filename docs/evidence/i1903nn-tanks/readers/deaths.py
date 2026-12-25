from split import *
import sqlite3,json
for b in sys.argv[1:]:
    O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
    for o in sorted(O,key=lambda o:sorted(o['members'].values())):
        a=stack0(o['hits'])
        D=[((t-o['start'])/1000,o['members'][g],json.loads(p)) for t,g,p in db.execute(f"select t,guid,payload from event_row where feature='death' and type='died' and guid in ({','.join(map(str,o['members']))}) and t between ? and ? order by t",(o['start'],o['start']+130000))]
        if D or '-v' in sys.argv: print(b[-3:],o['label'],'stand',a,'|'.join(f"{t:.1f} {s} {str({k:v for k,v in p.items() if k in('killer','spell','cause','by','killer_entry','killer_name','overkill','source')})[:140]}" for t,s,p in D))
