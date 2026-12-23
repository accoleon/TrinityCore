"""overlap.py: the tank's way in the overlap that brings pulls 22-24: place each 2 s, distance to the Avatar's pack, and the chain/jail/shelter/step rows"""
import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
for S,k in(('qr','aa'),('qr','ad'),('qf','aa'),('qf','ad')):
    P=next(iter(mj.load(f'/tmp/qw/{S}/p',[k]))); o=keys.build(P); pl=o['pulls']; f=lambda r: min(x[0] for x in pl[r]) if pl.get(r) else 1e9
    b=min(f(22),f(23),f(24)); a=max(e[0] for e in P['ev'] if e[2]=='pull' and e[3]=='leftover' and e[4].get('result')=='overlap' and e[0]<b)
    tank=next(g for g,x in P['mem'].items() if x.startswith('Bloo'))
    print(S,k,round(a),'->',round(b)); last=-9;seen=set()
    for e in P['ev']:
        if not a-1<=e[0]<=b+1 or e[1]!=tank: continue
        if e[5] is not None and e[0]-last>=2: last=e[0]; print(f'   {e[0]-a:5.1f} ({e[5]:.0f},{e[6]:.0f})')
        if (e[2],e[3]) in(('pull','chain'),('pull','jail'),('pull','pace'),('step','hold'),('pull','hold'),('shelter','phase'),('pull','jail_wait'),('shelter','leave'),('pull','walk_plan'),('pull','patrol'),('pull','approach')) and e[4].get('result') not in('member_wait','party_approach'):
            r=(e[3],e[4].get('result'),e[4].get('why') or e[4].get('hold') or e[4].get('kind') or '')
            print(f'        {e[0]-a:5.1f}',r,{x:e[4][x] for x in('leg_yd','seconds','wait_yd','late','far','together','lands_ms','route_pull','distance','name','jail_ms') if x in e[4]})
