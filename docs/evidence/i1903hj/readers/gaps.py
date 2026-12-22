"""gaps.py PKL SPEC [SIDE to print] : gaps between global-cooldown presses 0-40 s, what the server rows say in them"""
import sys,pickle,collections as Co,statistics as st,json
S=pickle.load(open(sys.argv[1],'rb')); spec=sys.argv[2]; show=sys.argv[3].split(',') if len(sys.argv)>3 else []; N=S['ref']['names']
OFF={'Pummel','Kick','Avatar','Charge','Spell Reflection','Die by the Sword','Evasion','Cloak of Shadows','Feint','Adrenaline Rush','Battle Stance','Defensive Stance','Rallying Cry','Sweeping Strikes','Preparation','Tricks of the Trade','Liquid Luster','Sprint','Heroic Leap','Shadowstep','Grappling Hook','Keep It Rolling','Crimson Vial'}
tot=[]
for side,s in S.items():
    g=[k for k,v in s['who'].items() if v==spec][0]; P=[];last={}
    for t,p,sp,tg,d in sorted(s['C'],key=lambda x:x[0]):
        n=N.get(sp,str(sp))
        if p!=g or not 0<=t<=40 or n in OFF: continue
        if n=='Mortal Strike' and side=='ref' and P and P[-1][1]=='Bladestorm' and t-P[-1][0]<5.2: continue
        if n=='Pistol Shot' and P and t-P[-1][0]<.5: continue
        if t-last.get(n,-9)<.35: continue
        last[n]=t; P.append((t,n))
    G=[]
    for (a,n),(b,m) in zip(P,P[1:]+[(40,'end')]):
        ln={'Bladestorm':4.6,'Killing Spree':2.6}.get(n,0); 
        if b-a-ln>1.45: G.append((a+ln,b,n,m))
    idle=sum(b-a-1 for a,b,_,_ in G)
    print('%-4s presses %d  idle beyond a cooldown %.1f s in %d gaps  bladestorm/killing spree %d'%(side,len(P),idle,len(G),sum(n in('Bladestorm','Killing Spree') for _,n in P)))
    if side!='ref': tot.append((len(P),idle))
    if side in show:
        for a,b,n,m in G:
            c=Co.Counter()
            for u,q,k,d,x,y in s.get('X',[]):
                if q==g and a<=u<=b: c[k+':'+str(d.get('what') or d.get('result') or d.get('reason') or d.get('outcome') or d.get('spell') or '')[:28]]+=1
            print('   %5.1f-%5.1f after %s before %s  %s'%(a,b,n,m,dict(c.most_common(9))))
if tot: print('ours median presses %.0f idle %.1f'%tuple(st.median(x[i] for x in tot) for i in(0,1)))
