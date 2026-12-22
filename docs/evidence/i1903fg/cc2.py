"""Damage of the Shred or Swipe that spends Clearcasting 135700, by the stacks it stood at. cc2.py DB.sqlite
Ratio inside one run, bot, target entry, crit and the same Tiger's Fury / Incarnation / Sudden Ambush state; only casts whose Clearcasting was removed by the cast (remove_mode 1)."""
import sqlite3,json,collections,math,statistics as st,sys,bisect
db=sqlite3.connect('file:%s?mode=ro&immutable=1'%sys.argv[1],uri=True)
H=collections.defaultdict(list);RM=collections.defaultdict(list);UP=collections.defaultdict(list)
for r,g,t,ty,p in db.execute("select run_id,guid,t,type,payload from event where type in('aura','done') and guid in (select distinct guid from encounter_player where spec=103) order by t"):
    p=json.loads(p)
    if 'spell' not in p: continue
    if ty=='done':
        if p['spell'] in(5221,106785): H[r,g].append((t,p['spell'],p.get('target_entry'),p['crit'],p['amount'],p['killed']))
    elif p['spell']==135700 and p['what']=='remove' and p.get('remove_mode')==1: RM[r,g].append((t,p['stacks']))
    elif p['what'] in('apply','remove'): UP[r,g,p['spell']].append((t,p['what']))
def up(k,s,t):
    L=UP[k+(s,)]; i=bisect.bisect_left(L,(t-60,''));  return i>0 and L[i-1][1]=='apply'
G=collections.defaultdict(lambda:collections.defaultdict(list)); n=collections.Counter()
for k,L in H.items():
    R=RM[k]; T=[x[0] for x in R]
    for t,s,e,c,a,killed in L:
        if killed or not a: continue
        i=bisect.bisect_left(T,t-120); near=[R[j] for j in range(max(0,i-1),min(len(R),i+3)) if abs(R[j][0]-t)<=120]
        stk=near[0][1] if near else 0
        G[k+(s,e,c)+tuple(up(k,b,t) for b in(5217,102543,1244483,449646))][stk].append(math.log(a)); n[s,stk]+=1
print(dict(n))
for a,b in((1,2),(0,1),(0,2)):
    d=[];w=[]
    for q in G.values():
        if len(q[a])>=2 and len(q[b])>=2: d.append(st.mean(q[b])-st.mean(q[a])); w.append(1/(1/len(q[a])+1/len(q[b])))
    m=sum(x*y for x,y in zip(d,w))/sum(w); sd=math.sqrt(sum(y*(x-m)**2 for x,y in zip(d,w))/sum(w)/max(1,len(d)-1))
    print('stacks %d against %d: ratio %.3f (%.3f to %.3f), %d groups'%(b,a,math.exp(m),math.exp(m-2*sd),math.exp(m+2*sd),len(d)))
