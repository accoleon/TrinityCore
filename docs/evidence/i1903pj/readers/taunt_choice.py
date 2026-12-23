import pickle,glob,collections as C
R='/home/accoleon/wowmidnight-runtime/evidence/i1903pj/pk/'
n=C.Counter();rows=[]
def blow(e): return e[4].get('damage',0)+e[4].get('absorbed',0)
for f in sorted(glob.glob(R+'*/*.pkl')):
    P=pickle.load(open(f,'rb')); m=P['mem']; ev=P['ev']; dd=C.Counter(e[1] for e in ev if (e[2],e[3])==('damage','done'))
    T=max([g for g in m if m[g] in('Blood','Brewmaster')],key=lambda g:dd[g])
    hits=[e for e in ev if (e[2],e[3])==('damage','taken') and e[1]!=T and dd[e[1]]>100 and e[4].get('source_entry') and e[4].get('spell') in(0,1246847) and blow(e)]
    typ=C.defaultdict(list)
    for e in hits: typ[e[4]['source_entry']].append(blow(e))
    typ={k:sorted(v)[len(v)//2] for k,v in typ.items()}
    for e in ev:
        if e[1]==T and e[2]=='rotation' and e[3]=='cast' and e[4].get('what')=='peel':
            t=e[0]; n['taunts and grips on a loose creature']+=1
            for h in hits:
                if t+.2<h[0]<t+2.5 and h[4]['source_entry']!=e[4]['target_entry']:
                    a=blow(h)/max(h[4].get('max_hp') or 1,1); b=typ.get(e[4]['target_entry'],0)/max(h[4].get('max_hp') or 1,1)
                    if a>=.4 and a>1.5*b:
                        n['a heavier creature struck another member within 2.5 s']+=1; n['  of them, that blow killed']+=bool(h[4].get('killed'))
                        rows.append((f[-9:-4],round(t,1),e[4]['spell'],e[4]['target'],'%.2f'%b,h[4]['source'],m[h[1]],round(h[0]-t,1),'%.2f'%a,h[4].get('killed'))); break
print(dict(n)); print(*rows,sep='\n')
