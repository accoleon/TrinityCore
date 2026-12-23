"""net.py: worth.py's replay with the harm each creature did to our +24 (+20) parties a second, net of what the tank mitigates and absorbs included; tank and others apart, and the square of the load on the tank"""
import worth; from worth import *
NET={'rgb':{245139:(31,0),245143:(73,1),245145:(112,6),245146:(88,149),245190:(53,0)},'rga':{245139:(21,0),245143:(36,3),245145:(149,2),245146:(52,113),245190:(33,1)}}
NET['qzb']=NET['rgb'];NET['qza']=NET['rga']
def go(al,aT,fT,p,net,until,eff=.7,dt=.5):
    al=dict(al); t=0; held=None; K=O=Q=0
    while al and t<min(until,300):
        n=len(al); big=min(n,14); ar=look(aT,big); fo=look(fT,big)
        if n>=3: held=pick2(al,held,p)
        elif held not in al: held=min(al)
        k=sum(net[v[0]][0] for v in al.values() if v[0] in net)/1e3; o=sum(net[v[0]][1] for v in al.values() if v[0] in net)/1e3
        K+=k*dt; O+=o*dt; Q+=k*k*dt
        for g in list(al):
            e,l,f=al[g]; l-=ar*dt+fo*(1-eff)*dt/n+(fo*eff*dt if g==held else 0)
            if l<=0: del al[g]
            else: al[g]=(e,l,f)
        t+=dt
    return t,K,O,Q
if __name__=='__main__':
    for t in G:
        TB=tab(G[t]); CURVE[0]=TB; tot=[[0]*4,[0]*4]; rows=[]
        for k in G[t]:
            for t0,nx,al in starts(k):
                if not any(v[0]==245143 for v in al.values()): continue
                r=[go(al,*TB,p,NET[t],nx-t0) for p in(RULES[0][1],RULES[2][1])]
                for i in(0,1):
                    for j in range(4): tot[i][j]+=r[i][j]
                rows.append((k,round(t0),len(al),any(v[0]==245146 for v in al.values()),*['%.1f>%.1f'%(a,b) for a,b in zip(*r)]))
        print(t,'fights with a Totemcaller',len(rows),'secs, tank M, others M, tank square:',' '.join('%.1f>%.1f (%+.1f%%)'%(a,b,100*(b/a-1)) for a,b in zip(*tot)))
        for r in rows: print('   ',r)
