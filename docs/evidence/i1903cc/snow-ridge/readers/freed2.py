from common import *
# Blessing of Freedom casts in the 8 s before a wind starts, against all; and how tombs that land in the 8 s before a wind end before it
for n,rn in SETS+[(LIVE,a) for a in(6,7,8,9)]:
    c=o=0; tb=ob=0; m=0
    for k in keys(n,rn):
        if not k.snow: continue
        m+=(k.hi-k.snow)/60000
        W=[]
        for t,p in k.q("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='phase' order by t",rn,k.inst):
            j=json.loads(p)
            if j.get('ms_until_wind',0)>0 and j.get('phase')!='wind':
                w=t+j['ms_until_wind']
                if not W or w-W[-1]>8000: W.append(w)
                else: W[-1]=w
        for t,p in k.q("select t,payload from event_row where run_id=? and instance_id=? and feature='rotation' and payload like '%1044,%' and t between ? and ?",rn,k.inst,k.snow,k.hi):
            j=json.loads(p)
            if j.get('spell')==1044 and ('hp_from' in j or 'site' in j): o+=1; c+=any(-500<w-t<8000 for w in W)
        for b,e in k.q("select begin_ms,end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 and begin_ms between ? and ?",rn,k.inst,k.snow,k.hi):
            for w in W:
                if 0<w-b<8000: tb+=1; ob+=(e or 1e18)>w
    print(n[-6:],rn,'Freedom in the 8 s before a wind',c,'of',o,'| tombs landing in the 8 s before a wind',tb,'%.2f/min'%(tb/m),'still standing at its start',ob,'%.2f'%(ob/max(1,tb)))
