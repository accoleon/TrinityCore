import sys,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers'); import mj,keys
# replay of the new Lay on Hands row: first member at 35 percent or less in reach of the last health reading, cooldown 252 s
for P in mj.load('p'):
    if P['s'][0]=='c': continue
    g=next(k for k,v in P['mem'].items() if v=='Holy'); o=keys.build(P); ready=0; out=[]; old=[]; forb={}
    for t,w,f,y,d,*_ in P['ev']:
        if t>o['end']: break
        if w==g and f=='heal' and y=='cast' and d['spell']==633: old.append((round(t),round(d['now_pct'])))
        if f=='damage' and y=='taken' and w in P['mem'] and t>=ready:
            h=100*d['hp']/d['max_hp']
            if 0<h<=35: out.append((round(t),P['mem'][w][:5],round(h), any(x==w and t<u<t+10 for u,x in o['died']))); ready=t+252
    print(P['s'],'before',old,'\n   new row',out)
