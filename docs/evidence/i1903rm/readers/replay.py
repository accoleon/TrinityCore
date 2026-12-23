from cmp import *
import collections as C,statistics as S
PO=pickle.load(open('pool.pkl','rb')); L.removers.argtypes=[ctypes.c_int,D]; L.removers(1,15.); L.raise_=L['raise']; L.raise_.argtypes=[ctypes.c_int,D,D]
H=lambda p:-math.log1p(-min(p,.995))
def ends():
    """seconds until the maximum is the lasting one, per decision and member"""
    out={}
    for s in('qr','qz','rg'):
        for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
            P=pickle.load(open(f'{s}/{k}.pkl','rb')); mem=P['mem']; ser=C.defaultdict(list)
            for e in P['ev']:
                d=e[4]
                if e[2]=='damage' and e[3]=='taken' and e[1] in mem and d.get('max_hp'): ser[mem[e[1]]].append((e[0],d['max_hp']))
                elif e[2]=='heal' and e[3]=='done' and d.get('target_max_hp') and str(d.get('target_guid','')).startswith('Player'):
                    g=int(d['target_guid'].split('-')[-1],16)
                    if g in mem: ser[mem[g]].append((e[0],d['target_max_hp']))
            for m in ser: ser[m].sort()
            for r in ROWS:
                if (r['s'],r['k'])!=(s,k): continue
                for m in R5:
                    now,base=PO[s,k,round(r['t'],2)][m]
                    if not base: continue
                    # a member's own lasting maximum: the median of all its samples of the run below 1.12 of their lower quarter
                    v=sorted(x[1] for x in ser[m]); q=v[len(v)//4]; lasting=S.median(x for x in v if x<1.08*q)
                    if now and now>1.08*lasting:
                        e=next((x[0]-r['t'] for x in ser[m] if x[0]>r['t'] and x[1]<(now+lasting)/2),30.); out[s,k,round(r['t'],2),m]=(now,lasting,min(e,20.))
                    else: out[s,k,round(r['t'],2),m]=(now or lasting,now or lasting,0.)
    return out
def guess(E):
    """decisions without a sample of the tank's maximum within 4 s: the raised one when the row's own chance is nearer to its replay"""
    n=[]
    for r in ROWS:
        key=(r['s'],r['k'],round(r['t'],2)); e=E.get(key+('Blood',)); m=model_targets(r)
        if not m or not e or e[0]>1.08*e[1] or r['chance']<.03 or PO[key]['Blood'][0]: continue
        x=[]
        for v in(e[1],2.35e6): E[key+('Blood',)]=(v,v,0.); x.append(both(r,m[0],E)[0]['x'])
        up=abs(H(x[1])-H(r['chance']))+.03<abs(H(x[0])-H(r['chance'])); E[key+('Blood',)]=(2.35e6,e[1],5.) if up else e
        if up: n.append((r['s']+r['k'],r['lv'],round(r['t']),round(r['chance'],2),[round(v,2) for v in x]))
    print('raised by the replay:',n); return E
def both(r,tg,E):
    """(before, after) of one decision: the maximum of now for the whole fight; the raise until its end beside a fight, else none"""
    key=r['s']+r['k']; res=[]; old={m:F['MH'][key,m] for m in R5}; pools={m:r['hp'].get(m,1.) for m in R5} if r['beside'] else None
    for which in(0,1):
        for i,m in enumerate(R5):
            e=E.get((r['s'],r['k'],round(r['t'],2),m)); L.raise_(i,0.,0.)
            if not e: continue
            now,last,sec=e
            if which==0 or (r['beside'] and now>last): F['MH'][key,m]=now
            else: F['MH'][key,m]=last
            if which==1 and r['beside'] and now>last: L.raise_(i,sec,now-last)
        x=run(r,tg,pools=pools); res.append(x)
    for i in range(5): L.raise_(i,0.,0.)
    F['MH'].update({(key,m):v for m,v in old.items()}); return res
if __name__=='__main__':
    E=guess(ends()); pickle.dump(E,open('ends.pkl','wb')); A=[]
    for r in ROWS:
        m=model_targets(r)
        if not m: continue
        b,a=both(r,m[0],E); new=1-math.exp(-max(0,H(r['chance'])+(a['tank']+a['oth'])-(b['tank']+b['oth'])))
        A.append((r,dict(before=b['x'],after=a['x'],new=new,tank_new=max(0,r.get('tank',0) and -math.log1p(-min(r['tank'],.995))+a['tank']-b['tank']) if r.get('tank') else a['tank']),E.get((r['s'],r['k'],round(r['t'],2),'Blood'))))
    pickle.dump(A,open('replay.pkl','wb')); print(len(A),len(ROWS))
