"""tails.py: who the last one or two creatures alive are (after three or more in the same fight), outside bosses: seconds by entry and block, how far from the tank, and how many members hit them"""
import budget as B, collections as C, math, statistics as st
NAME={}
def main():
    c=B.sqlite3.connect(f'file:{B.DB}?mode=ro',uri=True)
    for e,n in c.execute("select json_extract(payload,'$.entry'),json_extract(payload,'$.name') from event where run_id=? and feature='pull' and type in('kill','engaged') group by 1",(B.RUN,)): NAME[e]=n
    PS=B.load(); T=C.defaultdict(C.Counter); N=C.Counter()
    for P in PS:
        for i in(0,1,2,4,5,6):
            if P['raw'][i] is None: continue
            N[P['lv'],i]+=1; peak=0
            for s in B.rng(P,i):
                if P['cls'][s]!='fight': peak=0; continue
                peak=max(peak,P['al'][s])
                if peak>=3 and P['al'][s]<=2:
                    for a,b,u,e in P['L']:
                        if int(a)<=s<=int(b) and e not in B.SUM and not (P['hp'][u]<3e6 and e!=241809): T[P['lv'],i][e]+=1/max(1,P['al'][s])
    for k in sorted(T): print(f'+{k[0]} {B.BL[k[1]]}: {sum(T[k].values())/N[k]:.0f} s a party;',', '.join(f'{NAME.get(e,e)} {e} {v/N[k]:.0f}' for e,v in T[k].most_common(6)))
main()
