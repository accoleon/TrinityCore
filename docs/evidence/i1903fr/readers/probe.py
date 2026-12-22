import re,sys,json
sys.path.insert(0,'/tmp/i1903fr')
from con import con
N=dict(zip('250 251 252 1480 577 581 102 103 104 105 1473 1467 1468 253 254 255 62 63 64 270 269 65 66 70 256 257 258 259 260 261 262 263 264 265 266 267 71 72 73'.split(),['Quor'+chr(97+i//26)+chr(97+i%26) for i in range(39)])); N['268']='Viadok'
P={'260':[1966,31224,185311],'264':[98008],'62':[45438,235450],'63':[235313],'64':[11426],'265':[104773],'268':[1241059,322507,322101],'270':[115203,116849],'269':[115203],
'102':[22812],'103':[22812,61336,22842],'104':[61336,22842,192081],'105':[102342],'577':[198589,196718],'581':[203720,204021,187827],'1467':[363916,374227],'1468':[363916,374227,357170,363534],'65':[432459,498]}
B={}
only=sys.argv[1:]
for s,L in P.items():
    if only and s not in only: continue
    b=N[s]; print(f'=== {s} {b}'); o0=con(f'bots cast {b} 836 self 100'); B[b]=set(int(x) for x in (re.search(r'auras: (.*)',o0) or [0,''])[1].split())
    for i in L:
        k=con(f'bots knows {b} {i}')
        if ' = 0' in k.split('\n')[0]: print(f'{i} not known'); continue
        o=con(f'bots cast {b} {i} self 40'); m=re.search(r'result (\d+) \| before: \S+ hp (\d+)/(\d+).*?after: \S+ hp (\d+)/(\d+)',o)
        if not m: print(i,o[:200]); continue
        r,a,am,c,cm=map(int,m.groups()); au=[int(x) for x in re.search(r'auras: (.*)',o)[1].split()]
        out=f'{i} result {r} hp {a/am:.2f}->{c/cm:.2f}'+(f' ({(c-a)/am*100:+.1f}% of max)' if c!=a else '')+(f' max x{cm/am:.3f}' if cm!=am else '')
        base=globals().setdefault('B',{}).get(b); 
        aid=set(au) if base is None else set(au)-base
        det=[]
        cand=[i]+[x for x in aid if x!=i][:6] if base is not None else [i]
        for x in cand:
            z=con(f'bots aura {b} {x}')
            e=re.search(r'aura \d+ effects(.*)',z); n=re.search(r'aura \d+ (.*?): present stacks (\d+) remaining (-?\d+)ms',z)
            if n: det.append(f"{x} {n[1]} x{n[2]} {int(n[3])/1000:.1f}s{re.sub(r'(\.\d)\d+',r'\1',e[1]) if e else ''}")
        print(out,'|',' ; '.join(det) or 'no aura of its own',flush=True)
        B.setdefault(b,set()).update(au)
