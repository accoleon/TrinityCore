import sys; sys.path.insert(0,'/tmp/ob')
from d import *; import math,statistics as st
rows=[]
for k in keys(sys.argv[2] if len(sys.argv)>2 else '24460440'):
    g={k['M'][x][2]:x for x in k['M']}['tank']
    E=ev(k,['chain','secure'],5,140,g)
    stand=[e[0] for e in E if e[5].get('result')=='stand']; 
    if not stand: print(k['name'],'no stand'); continue
    stand=stand[0]; first=[e[0] for e in E if e[5].get('result') in('draw','draw_failed','ring')][0]
    I=[];o={}
    for e in E:
        r=e[5].get('result')
        for a,b,n in(('healer_wait','healer_wait_end','wait'),('fetch','fetch_end','fetch')):
            if r==a: o[n]=e[0]
            if r==b and n in o: I.append((o.pop(n),e[0],n))
    reg=[e[0] for e in E if e[5].get('result') in('regroup','to_place')]; reg=min([r for r in reg if r>25] or [stand])
    S=c.execute("select (t-?)/1000.0,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t",(k['s'],k['run'],g,k['s']+int(first*1000),k['s']+int(stand*1000))).fetchall()
    T=C.Counter(); sec=[(round(e[0],1),e[5].get('result'),e[5].get('unheld')) for e in E if e[3]=='secure']
    for p,q in zip(S,S[1:]):
        dt=q[0]-p[0]; m=(p[0]+q[0])/2; v=math.dist(p[1:],q[1:])/max(dt,.01); 
        n=next((n for a,b,n in I if a<=m<=b),None)
        if not n:
            if m>reg: n='to_stand'
            elif v<4: n='slow'
            elif q[2]-p[2]>1.0*dt and '24460440' in str(k['rt']): n='back'
            elif v>8.5: n='fast'
            else: n='run'
        T[n]+=dt
    dist=sum(math.dist(p[1:],q[1:]) for p,q in zip(S,S[1:]))
    tl=[round(e[0],1) for e in ev(k,['move_ability'],0,stand+1,g) if e[5].get('spell')==116841 and e[5].get('result')=='ok']; ro=[round(e[0],1) for e in ev(k,['move_ability'],0,stand+1,g) if e[5].get('spell')!=116841 and e[5].get('result')=='ok']
    print(k['name'],'first %.1f to_place %.1f stand %.1f path %.0f'%(first,reg,stand,dist),{a:round(b,1) for a,b in sorted(T.items())},'TL',tl,'Roll',ro,'secure',sec)
    rows.append((first,reg,stand,dist)+tuple(T[x] for x in('wait','fetch','back','slow','run','fast','to_stand')))
print('median first,to_place,stand,path,wait,fetch,back,slow,run,fast,to_stand',[round(st.median(x),1) for x in zip(*rows)])
