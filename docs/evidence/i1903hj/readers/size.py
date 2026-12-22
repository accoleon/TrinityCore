"""size.py PKL SPEC : the reference's damage a second as it would be on packs of our size, and what is left between that and ours.
Total of a strike on n creatures: n up to the cap, sqrt(cap x n) above it (Spell::DamageDoneAndTriggered's square root rule; caps from the tooltips); single-target abilities: 1.
Copies of Blade Flurry 22482: n creatures struck, no square root. Left over = strikes a minute x base damage a hit x critical share."""
import sys,pickle
exec(open('strikes.py').read().split("print('%-26s")[0])
CAP={50622:8,446005:8,845:5,315961:5,1300660:5,167105:8,271881:5,429951:5,1310209:8,1310088:8,1306639:8,22482:99}
T=lambda sp,n:n if n<=CAP[sp] else (CAP[sp]*n)**.5
tot=[0,0,0];rows=[]
for sp in set(A)|set(B):
    a,b=A.get(sp),B.get(sp); ra=a['dps'] if a else 0; rb=b['dps'] if b else 0; s=ra
    if a and b and sp in CAP: s=ra*T(sp,b['n'])/T(sp,a['n'])
    elif a and b and a['n']>1.3 and sp not in(388539,262115,315585): s=ra*min(1,b['n']/a['n'])
    elif a and b and sp in(388539,262115,315585): s=ra*min(1,b['spm']*b['n']/(a['spm']*a['n']))   # bleeds and the poison tick on as many creatures as carry them
    s=min(s,ra)
    tot[0]+=ra;tot[1]+=s;tot[2]+=rb
    if a and b and max(ra,rb)>1e4: rows.append((s-rb,sp,ra,s,rb,b['spm']/a['spm'],b['base']/a['base'],(1+b['crit'])/(1+a['crit'])))
print(spec,'k a second: reference %.0f, the reference on our pack size %.0f, ours %.0f; size explains %.0f%% of the gap'%(tot[0]/1e3,tot[1]/1e3,tot[2]/1e3,100*(tot[0]-tot[1])/(tot[0]-tot[2])))
for l,sp,ra,s,rb,x,y,z in sorted(rows,reverse=True): print('%7d %-20s ref %4.0f at our size %4.0f ours %4.0f left %4.0f | strikes %.2f base a hit %.2f (falls with creatures) crit %.2f'%(sp,(N.get(sp) or '?')[:20],ra/1e3,s/1e3,rb/1e3,l/1e3,x,y,z))
