"""stage.py OUT ROUND: eight parties of route blood (i1903ts's stage, from the pulls before the ridge) and six of log-22980036 (i1903uq's
parties at the ridge, cooldowns as its keys have them at the first ridge blow plus the walk there), with new names."""
import re,sys,sqlite3,json,statistics as st,collections as C
A='/home/accoleon/wowmidnight/stacks/active/'
out,rnd=sys.argv[1],int(sys.argv[2]);WALK=110
s=open(A+'i1903ts/tree/docs/evidence/i1903ts-ridge/set.stage').read()
i=[m.end() for m in re.finditer(r'^party .*\n(?:  .*\n)+',s,re.M)]
blood=s[s.index('bot '):i[7]]
blood=re.sub(r'\b(Zu[a-z]*?)ts([a-h])\b',lambda m:m[1]+{1:'va',2:'vc',3:'vd'}[rnd]+m[2],blood)
q=open(A+'i1903uq/tree/docs/evidence/i1903uq-plus21/set.stage').read()
j=[m.end() for m in re.finditer(r'^party .*\n(?:  .*\n)+',q,re.M)]
logr=q[q.index('bot '):j[5]]
names={m[1] for m in re.finditer(r'^bot (\w+)',logr,re.M)}
import base
D=C.defaultdict(list);n=0
c=sqlite3.connect(base.W+'uq/uq.sqlite')
for S in base.keys('uq'):
    n+=1
    for g,m in S['members'].items():
        last={}
        for t,p in c.execute("select t,payload from event_row where guid=? and instance_id=? and feature='cooldown' and type='cast'",(g,S['instance'])):
            p=json.loads(p);t=(t-S['start'])/1000
            if t<S['from'] and p['cooldown_ms']>=45000: last[p['spell']]=t+p['cooldown_ms']/1000-S['from']
        for sp,left in last.items(): D[m[0][:-2],sp].append(max(0,left))
cd={k:round(st.median(v+[0]*(n-len(v)))) for k,v in D.items()}
def party(m):
    out=[]
    for nm in m[1].split(','):
        out+=[f'  cooldown {nm} {sp} {left+WALK}\n' for (b,sp),left in sorted(cd.items()) if nm[:-2]==b and left>0]
    return m[0]+'  cleared 3207\n  pulls_done 30\n'+''.join(out)
logr=re.sub(r'^party (\S+)\n(?:  .*\n)+',party,logr,flags=re.M)
for nm in sorted(names,key=len,reverse=True): logr=re.sub(rf'\b{nm}\b',nm[:-2]+{1:'w',2:'x',3:'y'}[rnd]+nm[-1],logr)
open(out,'w').write('# Eight parties of route blood and six of log-22980036 at +21, begun before the pack of the ridge\'s Avatar of Determination.\n\n'+blood+'\n'+logr)
