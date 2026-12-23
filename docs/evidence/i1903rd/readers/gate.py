import pickle,sys
sys.path.insert(0,'/tmp/i1903rd/a/rd'); import mj
for d in ('qz','qr'):
    for k in 'aa ab ac ad ba bb bc bd'.split():
        P=pickle.load(open(f"/tmp/i1903rd/s_{d}_{k}.pkl","rb")); m=P['mem']; out=[]
        for t,g,f,y,p,x,z in P['ev']:
            if f=='controller' and y=='order' and p.get('kind')=='gate' and p.get('state') in('cancelled','missed','expired','refused','landed') and t<700:
                out.append(f"{t:.0f}{m.get(g,'-')[:4]}:{p.get('spawn')%100000}:{p['state'][:4]}/{p.get('reason','')}@{p.get('age_ms',0)/1000:.0f}s")
            if f=='gate' and y=='done': out.append(f"DONE {t:.0f}")
            if f=='pull' and y=='pull' and p.get('entry')==241812: out.append(f"BOSS {t:.0f}"); 
            if f=='pull' and y=='chain' and p.get('result') in('begin','gathered') and t<400: out.append(f"[{p['result']} {t:.0f}]")
        print(d,k,' '.join(out))
