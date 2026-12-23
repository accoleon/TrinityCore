"""l.py DIR KEY A B: compact pull rows"""
import sys,pickle
D={}
def P(d,k):
    return D.setdefault((d,k),pickle.load(open(f"/tmp/i1903rd/s_{d}_{k}.pkl","rb")))
def show(d,k,a,b,want):
    for e in P(d,k)["ev"]:
        if a<=e[0]<=b and (f"{e[2]}.{e[3]}" in want or e[2] in want):
            x={q:(round(v,2) if isinstance(v,float) else v) for q,v in e[4].items() if q not in("instance_id","party","difficulty","map_id","healer_mana_pct","key_level","not_fighting","off_tank","tank","route_name","tank_name") and v not in("",-1,None)}
            print(f"{e[0]:.1f} {P(d,k)['mem'].get(e[1],'-')[:4]} {e[2]}.{e[3]} "+" ".join(f"{q}={v}" for q,v in x.items())[:N])
N=int(sys.argv[6]) if len(sys.argv)>6 else 260
if __name__=="__main__": show(sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]),set(sys.argv[5].split(",")))
