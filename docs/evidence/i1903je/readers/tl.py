"""tl.py DB RUN WAVE.pkl SFX FROM TO [member]: a member's seconds: damage with health left, heals received, casts, refused rows, moves, orders."""
import sys; sys.path.insert(0,'rd')
from common import *
from names import N as DB2
db,run,f,sfx,a,b=sys.argv[1:7]; who=sys.argv[7] if len(sys.argv)>7 else 'healer'
P=pickle.load(open(f,'rb'))[sfx]; T=P['T']; g=P['guid'][who]; gs={v:k for k,v in P['guid'].items()}
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
def nm(s): return (DB2(s) or str(s)).replace(' ','')
S=lambda x:round(x/1e3)
for t,gg,fe,y,p,x,yy in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({','.join(map(str,P['guid'].values()))}) and t between ? and ? order by t,id",(int(run),T+float(a)*1000,T+float(b)*1000)):
    k=fe+'.'+y; d=json.loads(p); s=f"{(t-T)/1000:6.2f}"
    if k=='heal.done':
        if CODE.get((d.get('target') or '')[:4])==who and d.get('effective',0)>40000: print(s,'   +',S(d['effective']),nm(d['spell']),'from',gs[gg][:4])
        continue
    if gg!=g: continue
    if k=='damage.taken': print(s,'  -',S(d.get('health_removed',0)),f"abs{S(d.get('absorbed',0))}",nm(d['spell']) if d.get('spell') else 'melee',d.get('source'),(d.get('source_guid') or '')[-4:],'hp',S(d.get('hp') or 0))
    elif k=='heal.cast': print(s,'HEAL',nm(d['spell']),CODE.get(d['target'][:4]),round(d['now_pct']),'->',round(d['projected_pct']))
    elif k in('rotation.cast','rotation.cast_verified'): 
        if k=='rotation.cast' : print(s,'  cast',d.get('what'),nm(d.get('spell') or 0),'line',d.get('line'),d.get('target') or '')
        else: print(s,'CAST',nm(d['spell']),d.get('target') or '')
    elif k in('rotation.cast_unverified','rotation.cast_refused'): print(s,'  X',k[9:],nm(int(d['spell'])),d.get('why') or d.get('result'))
    elif k=='avoid.hazard': print(s,'  MOVE',d.get('what'),d.get('spell'),'yd',round(d.get('hazard_yd',0),1),d.get('chosen'),'pos',round(x),round(yy))
    elif k=='controller.order': print(s,'  order',d['kind'],d['state'],d['reason'],nm(d['spell']) if d['spell'] else '')
    elif k in('steer.leg',): print(s,'  leg',d['caller'],round(d['dst_x']-x,1),round(d['dst_y']-yy,1))
    elif k in('metrics.aura','damage.done','owner.claim','owner.release','controller.defensive_hit','facing.controller_end'): pass
    else: print(s,' ',k,str({q:v for q,v in d.items() if q in('what','why','result','reason','target','walk_yd','spell_name')})[:200])
