from stand import *
import sys
W=sys.argv[1]; SP=[int(x) for x in sys.argv[2].split(',')]
for p in P:
    cs=casts(p); B=[b[0][0] for b in bellows(p)]
    print('==',p['id'],p['enc']['result'],'bellows',[round(b) for b in B])
    print('   casts',[(round(t),DEF[s][0],round(min(((b-t) for b in B if b>=t-.1),default=999),1)) for t,n,s,g in cs if role(n)==W and s in SP])
    for t,n,fe,ty,d in p['ev']:
        if (fe,ty)==('controller','defensive_hit') and role(n)==W and d['driver_spell'] in BEL+(1234233,1234734):
            print('   hit@%.0f'%(t-2),d['driver_spell'],'pr %.0f low %.0f'%(d['projected_pct'],d['lowest_pct']),'DIED' if d['died'] else '','cov' if d['covered'] else '','own' if d['own_standing'] else '',d['order_state'],d['order_reason'],d['spell'],d['fired_lead_ms'],'none:'+d['none_why'] if d['no_defensive'] else '', 'pred',d['predicted_for_ms'],'seen',d['last_seen_before_land_ms'],'orders',d['orders'])
        if (fe,ty)==('controller','order') and d.get('kind')=='defensive' and role(d['bot'])==W and d['spell'] in SP and d['state'] in('issued','refused','cancelled','expired','missed','fired'):
            print('     %.1f order'%t,d['spell'],d['state'],d['reason'],'drv',d.get('driver_spell'),{k:v for k,v in d.items() if k in('fire_in_ms','land_in_ms')})
