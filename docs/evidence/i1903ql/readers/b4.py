from w import *
for s,p in(('qf','ba'),('qf','bb'),('qf','bc'),('qf','bd'),('no','ba')):
    P=next(mj.load(s+'/p',[p]))
    for t,g,f,y,d,x,z in P['ev']:
        if t>150:break
        if d.get('use_entry')==257419: print(s,p,round(t,1),f,y,{k:(round(v) if isinstance(v,float) else v) for k,v in d.items() if k not in('group','instance_id','boss','aura','use_entry','refresh_s')})
