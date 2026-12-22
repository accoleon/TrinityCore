"""Every Mark of the Wild and Battle Shout pressed in a +24 key's first 700 s while the party fights: who lacked it, who was alive."""
from common import *
K=pickle.load(open('all24.pkl','rb'))
for i,k in K.items():
    dead=C.defaultdict(bool); ev=[]
    for t,g,f,x,y,d in k['rows']:
        if f=='death.died': ev.append((t,'DIED '+k['members'].get(g,'?')))
        elif f=='death.revived': ev.append((t,'REVIVED '+k['members'].get(g,'?')))
        elif f=='metrics.aura' and d['spell'] in(1126,6673): ev.append((t,d['what']+' '+('MotW' if d['spell']==1126 else 'Shout')+' on '+k['members'].get(g,'?')+(' mode %s'%d.get('remove_mode') if 'remove_mode' in d else '')))
        elif f in('rotation.cast_verified','rotation.cast_unverified') and d['spell'] in(1126,6673): ev.append((t,'PRESS %s by %s %s'%(d['spell'],k['members'][g],d.get('why','')[:40])))
    print('==',k['name'])
    for t,e in ev:
        if -5<t<400: print('  %.1f %s'%(t,e))
