"""wave.py: this slice's wave: each gather's planned and met creatures, the chance planned and the chance of what was met (this build), the first death."""
from lib import *
L=NOW()
for f in sorted((f for f in F if f['set']=='ii'),key=lambda f:(f['level'],str(f['key']),f['tkey'])):
    d=f['d']; m=met(f); sfx=next(iter(f['role']))[-2:]
    print(sfx,'+%d'%f['level'],'chain',d['chain'],f"{f['tkey']:.0f}s",'planned',d['chosen'],'of',d['route_pulls'],'met',len(m),'Spirits',sum(e==SPIRIT for h,e,a in m),'chance planned %.2f'%d['proj_death_chance'],'met %.2f'%(chance(L,f) if m else 0),'first death',died(f) and round(died(f)),f['o']['outcome'],'fight',f['o']['fight_s'],'projected',d['proj_kill_s'],'patrols',d['patrols'],'beside',d['beside'])
