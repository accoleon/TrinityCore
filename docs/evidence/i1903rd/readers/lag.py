"""first gather: seconds the healer is >40 yd from the tank, healer pos at 25/30/35"""
import pickle,math
for d in('qr','qz'):
  for k in 'aa ab ac ad ba bb bc bd'.split():
    P=pickle.load(open(f"s_{d}_{k}.pkl","rb")); m=P['mem']; pos={}; far=0; lt=None; out=[]; nxt=16
    for t,g,f,y,p,x,z in P['ev']:
        if t>48: break
        n=m.get(g,'-')[:4]
        if x and n!='-': pos[n]=(x,z)
        if 'Holy' in pos and 'Bloo' in pos:
            q=math.dist(pos['Holy'],pos['Bloo'])
            if t>=nxt: out.append(f"{nxt}:{q:.0f}{pos['Holy'][0]:.0f},{pos['Holy'][1]:.0f}".replace(str(round(q)),str(round(q))+'@',1)); nxt+=4
            if lt and t>16 and q>42: far+=t-lt
            lt=t
    print(d,k,'far s',round(far),out)
