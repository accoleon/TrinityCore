from db2_rows import *
E={i:v for i,v in rows('WorldStateExpression')}
for i in (47942,49035,49036,49037,50645): print(i,E[i])
poi={i:v for i,v in rows('AdventureMapPOI')}
PC={i:v for i,v in rows('PlayerCondition')}
MT={}
for i,v in rows('ModifierTree'): MT[i]=v
kids={}
for i,v in MT.items(): kids.setdefault(v['Parent'],[]).append(i)
def mt(i,ind,seen):
    v=MT.get(i)
    if not v: return
    print('  '*ind+f"MT{i}",{k:x for k,x in v.items() if x and k not in('ID','Parent')})
    if v['Type']==2: pc(v['Asset'],ind+1,seen)
    for c in kids.get(i,[]): mt(c,ind+1,seen)
def pc(i,ind,seen):
    v=PC.get(i)
    if not v: print('  '*ind+f'PC{i} missing'); return
    print('  '*ind+f"PC{i}",{k:x for k,x in v.items() if x not in(0,-1,None,'') and k!='ID'})
    if i in seen: return
    seen.add(i)
    if v['WorldStateExpressionID']: print('  '*ind+'  WSE',E.get(v['WorldStateExpressionID']))
    if v['ModifierTreeID']: mt(v['ModifierTreeID'],ind+1,seen)
if __name__=='__main__':
    s=set()
    for i,v in poi.items():
        if v['QuestID'] in(91114,): show(i,v); pc(v['PlayerConditionID'],1,s)
    for c in(149335,149336): pc(c,0,s)
    # all prey normal: ws of each
