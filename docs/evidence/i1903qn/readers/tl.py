import sys,json; sys.path.insert(0,'r'); import mj,keys
s,p,t,who,back=sys.argv[1],sys.argv[2],float(sys.argv[3]),sys.argv[4],float(sys.argv[5]) if len(sys.argv)>5 else 9
P=next(mj.load(s,[p])); m=P['mem']; g=next(k for k in m if m[k]==who); hl=next(k for k in m if m[k]=="Holy")
for x in P['ev']:
    if not t-back<=x[0]<=t+.5: continue
    d=x[4]; k=(x[2],x[3]); dt=f"{x[0]-t:+6.2f}"
    if x[1]==g and k==('damage','taken'): print(dt,"HIT",d.get('spell'),d.get('kind'),"-%.0f%%"%(100*(d.get('health_removed') or 0)/d['max_hp']),"abs %.0f%%"%(100*(d.get('absorbed') or 0)/d['max_hp']),"-> %.0f%%"%(100*(d.get('hp')or 0)/d['max_hp']))
    elif k==('heal','done') and d.get('target_guid') and int(d['target_guid'].split('-')[-1],16)==g and (d.get('effective')or 0)>25000: print(dt,"   heal",d['spell'],"+%.0f%%"%(100*d['effective']/d['target_max_hp']),"-> %.0f%%"%d['target_hp_pct'])
    elif x[1]==hl and k in(('heal','cast'),('heal','nothing'),('rotation','cast_refused')): print(dt,"      CAST",x[3],{a:(round(b,1) if isinstance(b,float) else b) for a,b in d.items() if b not in(None,0,'')and a in('spell','target','now_pct','projected_pct','why','reason','spell_name','cast_ms','result','kind')})
    elif x[1]==hl and k==('rotation','cast_verified'): print(dt,"      ok",d.get('spell'),d.get('spell_name'),d.get('target'),d.get('target_name'))
    elif x[1]==g and k[0]=='controller' and k[1] in('defensive_hit','external_wait') or k==('rotation','defensive_order') and x[1]==g: print(dt,"  *",k[1],json.dumps({a:(round(b,1) if isinstance(b,float) else b) for a,b in d.items() if b not in(None,0,'')})[:420])
