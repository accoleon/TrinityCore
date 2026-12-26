# held.py <archive.sqlite> <run>: every death with what the rule kept back in the last 5 s (event `defensive_hold`), and why; the tanks' deaths with their form
from base import *
import sys
NM={22812:'Barkskin',61336:'Survival Instincts',48792:'Icebound Fortitude',55233:'Vampiric Blood',48707:'Anti-Magic Shell',19236:'Desperate Prayer',586:'Fade',1966:'Feint',5277:'Evasion',108271:'Astral Shift',104773:'Unending Resolve',108416:'Dark Pact',235450:'Prismatic Barrier',498:'Divine Protection',118038:'Die by the Sword',107574:'Avatar'}
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); U=dict(d.execute('select id,name from unit'))
n=any5=end=0
for m in load(sys.argv[1],int(sys.argv[2])):
    ev=[(t,j) for t,ty,j in m['E'] if ty=='defensive_hold']; st,=d.execute('select started_ms from keystone_run where id=?',(m['key'],)).fetchone()
    for t in deaths(m):
        n+=1; last=[e for e in ev if e[0]<=t-5][-1:]; w=last+[e for e in ev if t-5<e[0]<=t]; per=C.Counter(); why={}
        for k,(a,j) in enumerate(w):
            b=w[k+1][0] if k+1<len(w) else t
            for s in j['held'].split(): per[int(s)]+=b-max(a,t-5); why[int(s)]=(j['why'],round(j['hp_pct']))
        lastheld=[int(s) for s in w[-1][1]['held'].split()] if w else []
        later=[s for s in per if any(b==s and t-5<=a<=t for a,b in m['P'])]
        bad=[s for s in per if s not in later]; any5+=bool(bad); end+=bool(lastheld)
        k=d.execute('select source,spell,x,y,taken_auras from damage_taken where run_id=? and guid=? and killed=1 and abs(t-?)<50',(int(sys.argv[2]),m['guid'],st+t*1000)).fetchone() or (0,0,0,0,'')
        hits=' '.join(f'{h[0]-t:.1f}:{h[1]:.0f}' for h in m['H'] if t-5<=h[0]<=t and h[1]>=8)
        print(f"{m['route']} key {m['key']} spec {m['spec']} {t:.0f} s ({k[2]:.0f}, {k[3]:.0f}) {U.get(k[0])} spell {k[1]} | hits {hits} | held "+(', '.join(f"{NM.get(s,s)} {per[s]:.1f} s until {'the death' if s in lastheld else 'let go'} {why[s]}" for s in bad) or '-')+(f" | pressed {[NM.get(s,s) for s in later]}" if later else '')+(' | not in Bear Form' if m['spec']==104 and '5487' not in (k[4] or '') else ''))
print('deaths',n,'| one held at some moment of the last 5 s and not pressed',any5,'| still held at the death',end)
