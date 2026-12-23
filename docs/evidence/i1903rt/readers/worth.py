"""worth.py: a summoner's worth by what its next summon costs, against the logs' targets, and its replay on our fights.
cost a second = [health of the summon / party damage * what all enemies cost + its harm * its life in the area damage + the share of maximum health its finished casts take, on the harm of all, for as long as it holds] / seconds between two summons"""
import fit,sim,sys; from sim import *
# summon of an entry: health modifier over the summoner's, harm (others + .3 tank) a second of member health at +24, repeat, loss share, first cast's end, period, hold, stacks
CALL={245855:(0.65/7.5,0.,25.5,.15,8.05,6.1,25.,4),245143:(0.01/5,(73094+.3*15031)/1.2e6,16.,0,0,0,0,0)}
SPREAD=1.3; FOCUS=.3
def casts(life,first,period):
    if life<=0 or not period: return 0.
    lo,hi=life/SPREAD,life*SPREAD; n=0.; e=first
    while e<hi and e<300: n+=1. if lo>=e else (hi-e)/(hi-lo); e+=period
    return n
CURVE=[None]
def per(n):
    a,f=CURVE[0]; n=max(1,n); m=min(n,14); return (look(a,m)*m+look(f,m))/m if m>1 else 6e5
def callcost(e,full,al_n,harm,costs):
    h,hs,rep,s,first,period,hold,st=CALL[e]; H=h*full; d=per(al_n+1); life=H/(d*(1-FOCUS)); party=d*(al_n+1)
    out=H/party*costs+hs*life
    if s: out+=min(casts(life,first,period)*hold,st*rep)*s/(1-s)*harm
    return out/rep
base_worth=fit.worth; op=fit.pick
def harm(e):
    t,o=SEED.get(e,(80000,5000)); return (o+.3*t)/1.2e6
def worth(al,p):
    most=max(v[1] for v in al.values()); nc=sum(1 for v in al.values() if v[0] in CAST); over=nc>=p['ncast']
    c={h:cost(v[0],v[1],most,p,over) for h,v in al.items()}; tot=sum(c.values()); hs=sum(harm(v[0]) for v in al.values())
    H=sum(v[2] for v in al.values()); add={}
    for h,v in al.items():
        x=0.
        if v[0] in HEAL: x+=p['healk']*.2/29*(.26 if over else .13)*H/(3e6 if H>3e8 else 2.3e6)*tot
        if v[0] in CALL and p.get('call'): x+=callcost(v[0],v[2],len(al),hs,tot)
        add[h]=x
    c={h:c[h]+add[h] for h in c}; T=sum(c.values()); return {h:p['focus']*c[h]+T for h in al}
def pick2(al,held,p):
    if not p.get('call'): return op(al,held,p)
    w=worth(al,p)
    if any(v[0]==250478 for v in al.values()): w={h:(x if al[h][0]==250478 else 0) for h,x in w.items()}
    b=max(w,key=w.get); hold=p['hold']
    if held in w and p.get('hold1') and al[held][0]==245855: hold=p['hold1']
    return held if held in w and w[b]<=w[held]*hold else b
fit.pick=pick2; sim.pick=pick2
P1={**P0,'hold':1.2}
RULES=[('now',P1),('Totemcaller plain',{**P1,'summ':2}),('worth',{**P1,'call':1}),('worth, hold 1.5 on it',{**P1,'call':1,'hold1':1.5})]
G={t:[k for k in S if k[:3]==t] for t in('rga','rgb','qza','qzb')}
if __name__=='__main__':
    TB={t:tab(G[t]) for t in G}; TL={k:tab([k]) for k in('26968381','22980036')}; ST={t:[(k,round(t0),nx-t0,al) for k in G[t] for t0,nx,al in starts(k)] for t in G}
    import statistics as stt
    for lab,ks,tb in [('log24',['26968381'],TL['26968381']),('log21',['22980036'],TL['22980036'])]+[(t,G[t],TB[t]) for t in('rga','rgb')]:
        CURVE[0]=tb; V=C.defaultdict(list)
        for k in ks:
            for r in fit.A[k]:
                al=r[5]; most=max(v[1] for v in al.values()); cs=sum(cost(v[0],v[1],most,P1,False) for v in al.values()); hs=sum(harm(v[0]) for v in al.values())
                for v in al.values():
                    if v[0] in CALL: V[v[0]].append(callcost(v[0],v[2],len(al),hs,cs))
        print(lab,{e:'min %.3f median %.3f max %.3f'%(min(v),stt.median(v),max(v)) for e,v in V.items()})
    res={}
    for nm,p in RULES:
        f=[]
        for k in('26968381','22980036'): CURVE[0]=TL[k]; f.append(score(k,p)[0])
        res[nm]={}; line='%-24s fit %.3f %.3f'%(nm,*f)
        for t in G:
            CURVE[0]=TB[t]; r=res[nm][t]=[(k,t0,run(al,*TB[t],p,until=d,eff=.7),al) for k,t0,d,al in ST[t]]; b=res['now'][t]
            d=sorted([(100*(x[2][1]/max(1e-9,y[2][1])-1),x[0],x[1],round(y[2][1],1)) for x,y in zip(r,b)])[::-1]
            line+='\n    %s %+.1f s a key, harm %+.2f%%, over +1%%: %s'%(t,sum(x[2][0]-y[2][0] for x,y in zip(r,b))/len(G[t]),100*(sum(x[2][1] for x in r)/sum(y[2][1] for y in b)-1),[(round(a,1),k,s,h) for a,k,s,h in d if a>1])
        print(line,flush=True)
    for nm,_ in RULES[1:]:
        for a,b in(('Totemcaller plain',nm),): 
            print(nm,'fights that differ from Totemcaller plain',{t:[(x[0],x[1],round(y[2][0]-x[2][0],1),'%.2f%%'%(100*(y[2][1]/x[2][1]-1))) for x,y in zip(res[a][t],res[b][t]) if abs(y[2][1]-x[2][1])>1e-6] for t in G})
