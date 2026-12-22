"""beforeafter.py: the recorded first and second gathers of i1903hx, i1903ib and i1903ie: chosen by the build and by this one (the largest candidate within 25 percent with the joiners' chance), met, and the chance planned and met by either."""
from replay import *
def grown(): return NOW()
O=NOW.__globals__['build']('old',[(h:=subprocess.run(['git','-C',str(TREE),'show',f'{BASE}:{H}'],capture_output=True,text=True,check=True).stdout),[h:=h.replace(a,b) for a,b in HOOKED]][0] if False else __import__('functools').reduce(lambda s,ab:s.replace(*ab),HOOKED,subprocess.run(['git','-C',str(TREE),'show',f'{BASE}:{H}'],capture_output=True,text=True,check=True).stdout),('-DTRACE',))
L=NOW(); T=collections.defaultdict(list)
for f in F:
    d=f['d']; ch=d['chain']; m=met(f)
    if f['set'] not in ('ie','hx','ib') or ch not in (12,21) or d['beside'] or (ch==12 and d['seq']!=1) or not d['route_pulls'].startswith(('1.0','10.0')) or not m: continue
    best=None
    for ks,D in cands(ch):
        if best and size_(ks,D)>17: break
        p=prob(L,f,ks,D,joins(ch,ks))
        if best and p>.25: break
        best=(size_(ks,D),p,sum(c for c,_ in joins(ch,ks)))
    T[ch,f['level'],f['set']].append((d['chosen'],len(m),chance(O,f),best[0],best[1],chance(L,f),died(f) is not None,f['o']['outcome']=='wipe',d.get('proj_death_chance')))
for k,v in sorted(T.items()):
    md=lambda i:st.median(x[i] for x in v if x[i] is not None) if any(x[i] is not None for x in v) else float('nan')
    print(f"chain {k[0]} +{k[1]} {k[2]}: n {len(v)} deaths {sum(x[6] for x in v)} wipes {sum(x[7] for x in v)} | before: chosen {md(0):.0f} met {md(1):.0f} planned {md(8):.2f} met chance {md(2):.2f} | now: chosen without joiners {md(3):.0f} chance {md(4):.2f}, of the creatures met {md(5):.2f}")
print()
for s in ('ie','ii'):
    for f in sorted((f for f in F if f['set']==s and f['d']['chain']==21),key=lambda f:(f['level'],str(f['key']),f['tkey'])): print(s,next(iter(f['role']))[-2:],'+%d'%f['level'],f['d']['route_pulls'],f"ends {f['tkey']+f['o']['fight_s']:.0f} s",f['o']['outcome'])
