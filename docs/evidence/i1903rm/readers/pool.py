import pickle,collections as C,statistics as S
ROWS=pickle.load(open('rows2.pkl','rb')); R=['Blood','Holy','Arms','Elemental','Subtlety']; OUT={}
for s in('qr','qz','rg'):
    for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
        P=pickle.load(open(f'{s}/{k}.pkl','rb')); mem=P['mem']; ser={m:[] for m in R}; byname={}
        for e in P['ev']:
            d=e[4]
            if e[2]=='damage' and e[3]=='taken' and e[1] in mem and d.get('max_hp'): ser[mem[e[1]]].append((e[0],d['max_hp']))
            elif e[2]=='heal' and e[3]=='done' and d.get('target_max_hp') and str(d.get('target_guid','')).startswith('Player'):
                g=int(d['target_guid'].split('-')[-1],16)
                if g in mem: ser[mem[g]].append((e[0],d['target_max_hp']))
        for m in R: ser[m].sort()
        vb=[e[0] for e in P['ev'] if e[2]=='metrics' and e[3]=='aura' and e[4].get('spell')==55233]
        for r in ROWS:
            if (r['s'],r['k'])!=(s,k): continue
            t=r['t']; o={}
            for m in R:
                b=[x for x in ser[m] if x[0]<=t+.3][-1:]; w=[x[1] for x in ser[m] if t-90<x[0]<t+90]
                w.sort(); base=w[len(w)//4] if w else None      # the lower quarter: without a raise
                o[m]=(b[0][1] if b and t-b[0][0]<4 else None,base)
            OUT[s,k,round(t,2)]=o
pickle.dump(OUT,open('pool.pkl','wb'))
