from common import *
import sys
# who first hits each Yearling of the snow field (or none: she came by herself), what with, and from how far the tank was; wave 2
RN=int(sys.argv[1]); sp=mc.Spells(); names={(4252,-5631):'022a',(4247,-5637):'022b',(4273,-5616):'031a',(4280,-5618):'031b',(4310,-5603):'041a',(4316,-5601):'041b'}
C=Counter()
for k in keys(LIVE,RN):
    m={ (round(x),round(y)):b for b,x,y in k.q("select begin_ms,begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=%d and c.instance_id=? and u.entry=241808 and c.begin_y<-5590".replace("%d",str(RN)),k.inst)}
    print(k.suf,'Matriarchs',[(p,round(k.s(b))) for p,b in m.items()][:4])
    for u,b,x,y in k.q("select c.unit,c.begin_ms,c.begin_x,c.begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=%d and c.instance_id=? and u.entry=241809 and c.begin_y<-5590 order by c.begin_ms".replace("%d",str(RN)),k.inst):
        h=k.q("select t,guid,spell,amount+coalesce(absorbed,0) from damage_done where run_id=%d and target=? and t between ? and ? order by t limit 2".replace("%d",str(RN)),u,b-1500,b+1500)
        near=min(names,key=lambda p:(p[0]-x)**2+(p[1]-y)**2)
        C[names[near][:3], 'hit' if h else 'no hit']+=1
        print('   %s (%.0f,%.0f) at %.1f'%(names[near],x,y,k.s(b)),[(round(k.s(t)-k.s(b),1),k.members.get(g,('pet?',))[0][:4],sp.name(s) if s else 'melee',s) for t,g,s,a in h])
print(C)
