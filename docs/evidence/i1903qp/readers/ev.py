import sys; from plan import *
pid,a,b=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); who=sys.argv[4]; pat=sys.argv[5].split(',') if len(sys.argv)>5 else None
p=next(p for p in P if p['id']==pid)
for t,n,fe,ty,d in p['ev']:
    if a<=t<=b and (who=='*' or role(n)==who or role(d.get('bot'))==who) and (not pat or fe+'.'+ty in pat or fe in pat): print(f"{t:.2f}",role(n),fe+'.'+ty,{k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if v not in('',0,None,False)})
