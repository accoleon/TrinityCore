import sys,sqlite3
from sim import load,state
for db in sys.argv[1:]:
    print(db[-20:])
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for k in load(db,{'log-24460440'}):
        u=','.join(map(str,k[5])); h={}
        for t,s,x in d.execute(f'select t,spell,target from damage_done where instance_id={k[1]} and spell=196733 and target in({u}) and t between ? and ?',(k[2]-45000,k[2]+3000)): h.setdefault(x,t)
        for q in range(0,60):
            o=state(k,k[2]+q*500)
            if o and sum(x[1]<=8 for x in o)>=.8*len(o): break
        print(k[1],'slowed before stand+3',len(h),'0.8 at',q/2)
