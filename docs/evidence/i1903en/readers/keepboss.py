"""keep.py's replay at the kept distance of 35 yd outside boss fights only (the `encounter` table's windows cut out), and the boss windows alone: in a boss fight the healer's
band (32-40 yd from the boss) also binds the new spot, which the replay does not hold."""
import sqlite3,pickle,sec
import keep as K
W={}
for s in('dd','df','dg','dn'):
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
    for r,i,a,b in c.execute('select run_id,instance_id,opened_ms,ended_ms from encounter where map=2825'): W.setdefault((s,r,i),[]).append((a,b or 1<<62))
ALL=pickle.load(open('sec_ours.pkl','rb')); D0=K.DATA; keys=[]
for o in ALL: keys.append((o['set'],o['run'],K.PP[(o['set'],o['run'],o['suf'])]['inst']))
print('boss windows',sum(map(len,W.values())),'of parties',len(W), '| sample event t',D0[0][0][0],'opened',next(iter(W.values()))[0][0])
inb=lambda k,t:any(a<=t<=b for a,b in W.get(k,()))
for name,flag in(('outside boss fights',False),('boss fights',True)):
    K.DATA=[[x for x in H if inb(k,x[0])==flag] for k,H in zip(keys,D0)]; print(name)
    for k in(0,35): K.run(k)
