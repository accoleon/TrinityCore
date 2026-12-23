# the first incense lands on members that fight: what its burner does after it (casts, speed between position samples)
import math
exec(open('rog6.py').read().split("def run(")[0])
for rid in ('22980036','26968381','26976463','27177711','27217303','27263458'):
    r=m.resolve_ref(rid,c); pl=r.players(); act,names=r.master(); fs=lambda e:r.fs(e['timestamp'])
    x=[e for e in r.events('Casts') if 'Incense' in names.get(e['abilityGameID'],'') and e['type']=='cast'][0]; t=fs(x); w=x['sourceID']
    print('==',rid,round(t,1),pl[w]['spec']); print('  ',[(round(fs(e)-t,1),names.get(e['abilityGameID'])) for e in r.events('Casts') if e.get('sourceID')==w and t-12<fs(e)<t+16 and e['type']=='cast'])
    P=[(round(v[0]-t,2),round(v[2],1),round(-v[1],1)) for v in r.positions().get(f'{w}.0',[]) if t-1<v[0]<t+16]
    print('  ',[(a[0],b[0],round(math.dist(a[1:],b[1:])/(b[0]-a[0]),1)) for a,b in zip(P,P[1:]) if b[0]-a[0]>.4])
    try: print('  ',[(round(fs(e)-t,1),e['type'][:6],names.get(e['abilityGameID'])) for e in r.events('Buffs','Friendlies',t-3,t+16) if e.get('targetID')==w and any(q in names.get(e['abilityGameID'],'') for q in('Sprint','Steed','Stealth','Aura','Wolf','Rush','Freedom','Speed','Advance','Path'))])
    except BaseException: pass
