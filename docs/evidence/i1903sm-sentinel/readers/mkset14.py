"""mkset14.py > set.stage: fourteen parties at the pull of the Sentinel of Winter: 4 of route blood (+21), 4 of 24460440, 3 of 23320902 and 3 of 23351536, new names, the cooldowns their
logged players have left as that fight begins there, the walk from the entrance added."""
import re,sys,subprocess
src=open('mkset.py').read(); src=src[:src.index('#        log ')]
sys.argv=['mkset.py']; exec(src)
B=blocks(E+'i1903rz-blood/wave/set.stage'); RX=blocks('../rxset.stage')
S=[(26968381,'blood',4,28,B,200),(24460440,'log-24460440',4,32,RX,200),(23320902,'log-23320902',3,34,RX,200),(23351536,'log-23351536',3,34,RX,200)]
n=0
for run,route,copies,done,P,walk in S:
    p=next(p for p in P if f'  keystone_route {route}' in p); t='\n'.join(l for l in p if not re.match(r'  (pulls_done|cooldown|cleared|used|keystone_route) ',l))
    t=t[t.index('\nbot ')+1:] if not t.startswith('bot ') else t
    t=t.rstrip('\n'); at=next(q for q in load(run)['rec']['pulls'] if q.get('boss')=='Sentinel of Winter')['fight_start_s']
    names=re.findall(r'^bot (\S+)',t,re.M); spec={b:'-'.join(re.search(r'^bot '+b+r' (.*) 90$',t,re.M).group(1).split()[-2:]).lower() for b in names}
    keys={k.lower():v for k,v in left(run,at,walk).items()}
    for b in names: print(route,b,spec[b],len(keys.get(spec[b],[])),file=sys.stderr)
    extra=f'\n  keystone_route {route}\n  cleared 3207\n  pulls_done {done}'+''.join(f'\n  cooldown {b} {ab} {r}' for b in names for ab,r in keys.get(spec[b],[]))
    for _ in range(copies):
        out=t+extra
        for b in names: out=re.sub(r'\b'+b+r'\b',b[:-2]+'q'+'abcdefghijklmn'[n],out)
        n+=1; print(out+'\n')
