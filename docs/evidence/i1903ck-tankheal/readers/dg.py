import sys; ARG=sys.argv[1:]; sys.path.insert(0,'/tmp/ck/r')
src=open('/tmp/ck/r/ess.py').read().split("def table(")[0].split("sys.path.insert(0,'/tmp/ck/r')")[1].replace('ARG[0]','49998').replace("DeathKnight-Blood","Paladin-Holy")
exec(src)
from collections import Counter
G1=reft(460822); ap=sorted({(e['timestamp'],e['spellPower']) for e in r.events('Casts','Friendlies') if e.get('sourceID')==a and e.get('resourceActor')==1 and e.get('spellPower')}); A=tl(ap)
print('ref aura events',Counter((e['type'],e.get('stack')) for e in BUF if e['abilityGameID']==460822))
def waves(ev):
    W=[]
    for t,v in ev:
        if W and t-W[-1][0]<150: W[-1][1].append(v)
        else: W.append([t,[v]])
    return W
D=waves([(e['timestamp'],(e['amount']+e.get('absorbed',0))/(2 if e['hitType']==2 else 1)) for e in r.events('DamageDone','Friendlies') if e.get('sourceID')==a and e['type']=='damage' and e['abilityGameID']==433808])
def rep(l,D,G1,A,un=1):
    T=defaultdict(list)
    for t,v in D: T[at(G1,t-120)].append((sum(v)/at(A,t+1),len(v)))
    for k in sorted(T): print(l,'stacks',k,'waves',len(T[k]),'sum/SP %.2f'%S.mean(x[0] for x in T[k]),'per stack %.2f'%(S.mean(x[0] for x in T[k])/max(k,1)),'targets %.1f'%S.mean(x[1] for x in T[k]))
rep('ref',D,G1,A)
o=m.Ours('/tmp/ck/a17/be.sqlite'); al=[]
for P in o.parties(24):
    g=[k for k,v in P.members.items() if v['spec']=='Paladin-Holy'][0]
    G=tl([(t,0 if w==2 else (st or 1)) for t,w,st in o.q('select t,what,stacks from member_aura where guid=? and run_id=? and spell=? order by id',g,P.run,460822)])
    w=tl(o.q('select t,ap/1000.0/1.04 from damage_white where guid=? and run_id=? and ap>0 order by t',g,P.run))
    D=waves([(t,am/(2 if fl&2 else 1)) for t,am,fl in o.q('select t,amount+absorbed,flags from damage_done where guid=? and run_id=? and t>=? and spell=433808 order by t',g,P.run,P.start)])
    al+= [(at(G,t-120),sum(v)/at(w,t+1),len(v)) for t,v in D if at(w,t+1)]
T=defaultdict(list)
for k,s,n in al: T[k].append((s,n))
for k in sorted(T): print('ours stacks',k,'waves',len(T[k]),'sum/SP %.2f'%S.mean(x[0] for x in T[k]),'per stack %.2f'%(S.mean(x[0] for x in T[k])/max(k,1)),'targets %.1f'%S.mean(x[1] for x in T[k]))
