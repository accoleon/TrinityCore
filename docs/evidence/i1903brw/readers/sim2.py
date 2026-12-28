from sim import *
BOBc=casts.get(115399,[]); FB=casts.get(115203,[])
def cd(use,base,red):
    global_=[]
    ev=sorted([(t,1,3.0) for t in KS]+[(t,1,1.5) for t in TP]+[(t,1,red(n)) for t,n in avoid]+[(t,3,0) for t in use])
    rdy=-1e9;v=[]
    for t,k,a in ev:
        if k==1: rdy-=a if rdy>t else 0
        else:
            if rdy>t+.3: v.append((round(t),round(rdy-t)))
            rdy=max(t,rdy)+base if False else t+base
    return v
print('casts KS %d TP %d PB %d (elev %d) CI %d FB %s BOB %s avoid %d'%(len(KS),len(TP),len(PB),len(el),len(CI),[round(x) for x in FB],[round(x) for x in BOBc],len(avoid)))
for name in ['zero','pow','0.1','0.15','0.2','recip','0.3','0.4','0.5']:
    v,w1=run(model(name),16.0,2,PB,bob='all'); vb,_=run(model(name),20.0,2,PB,bob='all'); v2,w2=run(model(name),72.0,2,CI,ht=False,hasted=False);v3,_=run(model(name),90.0,2,CI,ht=False,hasted=False)
    print(f"{name:6} PB16 {len(v)} {sum(x for _,x in v):.0f}s w{w1:.0f} | PB20 {len(vb)} {sum(x for _,x in vb):.0f}s | CI72 {len(v2)} {sum(x for _,x in v2):.0f}s | CI90 {len(v3)} {sum(x for _,x in v3):.0f}s | FB330 {cd(FB,330,model(name))} | BOB120 {cd(BOBc,120,model(name))}")
