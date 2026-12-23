import pickle,sys,collections as C
d,k,a,b=sys.argv[1:5]; a=float(a);b=float(b)
P=pickle.load(open(f"{d}/{k}.pkl","rb")); m=P['mem']; H=[g for g,n in m.items() if n.startswith('Holy')][0]
last=None;n=0
for t,g,f,y,p,x,z in P['ev']:
    if t<a: continue
    if t>b: break
    if g!=H: continue
    if f in('damage','aura','power','buff') and y!='interrupted' or (f,y)==('heal','projection') : continue
    if (f,y)==('heal','done') and p.get('effective',0)<30000: continue
    s=f"{f}.{y} "+' '.join(f"{q}={v if not isinstance(v,float) else round(v,1)}" for q,v in p.items() if q in('spell','name','target','result','why','reason','effective','state','kind','caller','order_state','order_reason','owner','x','cause','hold','need','heal','pick','wait','path_len','d2'))
    if s==last: continue
    last=s; print(t,(round(x),round(z)) if x else '',s[:230])
