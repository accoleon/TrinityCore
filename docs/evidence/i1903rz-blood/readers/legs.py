"""The legs of one chain in each key: order, second, spawn, tank place; the pauses; joins. legs.py CHAIN DB..."""
import sys;from sides import *
ch=int(sys.argv[1])
for d in sys.argv[2:]:
    for S in keys(d):
        out=[];last=None
        for t,g,f,ty,p in S['ev']:
            if f=='pull' and ty=='chain' and p.get('chain')==ch:
                r=p['result']
                if r=='target':
                    if p['spawn_id']!=last: last=p['spawn_id'];out.append(f"{t:.0f}:{p['name'][:4]}{last%1000}({p['distance']:.0f}yd{' hold' if p.get('hold') else ''})")
                elif r in('pause','pause_end','begin','stand','jail_wait','meets','abort','end','joined','left','reorder','wait','order','draw','plan','resume'): out.append(f"{t:.0f}:{r}{'/'+str(p.get('why')) if p.get('why') else ''}{p.get('spawn_id','')and str(p['spawn_id']%1000)}")
            if ty=='engaged' and not p.get('in_pack'): out.append(f"{t:.0f}:JOIN {p['name'][:6]}{p['spawn_id']%1000}")
        if out and last: print(S['label'],' '.join(out)[:1500],'\n')
