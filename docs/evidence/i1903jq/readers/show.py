"""show.py RUN PARTY FROM TO [regex] - the party's rows of a window, one line each"""
import sys,re,json; from lib import *
p=load(sys.argv[1])[sys.argv[2]]; a,b=map(float,sys.argv[3:5]); rx=re.compile(sys.argv[5] if len(sys.argv)>5 else r'^(pull\.(leftover|chain|pull|engaged|kill|stand|route_pull|add|capacity|walk_plan|patrol_wait|healer_hold)|death|lead|shelter\.(target|hold|leave|phase|arrive))')
G=grid(p); L=[]
for t,k,K,d in p['rows']:
    if not(a<=t<=b and rx.search(K)): continue
    q=[f"{x}={v if not isinstance(v,float) else round(v,1)}" for x,v in d.items() if x not in("group","instance_id","guid","order_id","target_guid") and v not in("",None,0,False) and not x.startswith(("x","y","z","test_"))]
    L.append((t,(k[:5]+" "+K+" "+" ".join(q))[:360]))
for t,s in L: print(f'{t:7.1f} [{len(G["A"][int(t)])}] {s}')
