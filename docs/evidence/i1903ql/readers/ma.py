from w import *
R=json.load(open('ref.json'))
print('ref Matriarch on tank',[(round(x[0]),round(100*(x[4]+x[5])/(x[7] or 1))) for x in R['taken'] if x[2]==241808 and x[1]=='Blood'][:60])
print('ref M casts',C.Counter((x[2],x[3]) for x in R['enemy'] if x[1]==241808))
for s in('no','qf'):
  for P in mj.load(s+'/p',['ba','bb','bc','bd']):
    tk={v:k for k,v in P['mem'].items()}['Blood'];L=[];K=[]
    for t,g,f,y,d,_,_ in P['ev']:
        if t>560:break
        if g==tk and f=='damage' and y=='taken' and d.get('source_entry')==241808 and d.get('kind')=='melee' and d['outcome'] in('normal','crit','block'):
            L.append((round(t),round(100*((d.get('health_removed')or 0)+(d.get('absorbed')or 0))/d['max_hp']),round((d.get('original') or 0)/1e6,1),d.get('damage_mult')))
        if f=='damage' and y=='done' and d.get('killed') and d.get('target_entry')==241809:K.append(round(t))
    big=sorted(L,key=lambda q:-q[1])[:7]
    print(s,P['s'],'n',len(L),'median',sorted(q[1] for q in L)[len(L)//2] if L else None,'largest',sorted(big),'yearlings die',sorted(set(K)))
