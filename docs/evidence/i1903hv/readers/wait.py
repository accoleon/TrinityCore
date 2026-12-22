# from a wipe at The Hoardmonger to the next pull: what the party waited for
from common import *
for P in parties():
    if P['s'] not in('wb','wd','wf'): continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    for a,b in zip(H,H[1:]):
        print('==',P['s'],'wipe',round(a[2]),'next pull',round(b[1]),'after',round(b[1]-a[2]))
        last=None
        for t,g,k,p,x,y in P['ev']:
            if a[2]-1<=t<=b[1]+1 and k in('recovery.wipe_hold','recovery.wipe_hold_end','recovery.resume_state','recovery.resume','pull.healer_hold','pull.prepull','death.revived','pull.pull','pull.pullback','recovery.call','gate.pick'):
                d=J(p); s=' '.join(str(d.get(z)) for z in('waits_for','waited_for','state','lacking','result','why','call','name') if d.get(z) not in(None,''))
                if (k,s)!=last: print(f"   {t-a[2]:6.1f} {P['M'].get(g)} {k} {s} {d.get('seconds','')}")
                last=(k,s)
