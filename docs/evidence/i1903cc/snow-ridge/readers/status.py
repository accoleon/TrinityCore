from common import *
run=int(sys.argv[1]); name=sys.argv[2] if len(sys.argv)>2 else LIVE
sp=mc.Spells()
for k in keys(name,run):
    d=k.q("select t,guid,spell,source from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t",run,k.inst,k.lo,k.hi)
    d=[x for x in d if x[1] in k.members]
    def an(i):
        try: return k.unit(i)[1]
        except Exception: return '?'
    w=k.q("select t from event_row where run_id=? and instance_id=? and feature='recovery' and type='point' and payload like '%\"why\":\"wipe\"%' and t between ? and ?",run,k.inst,k.lo,k.hi)
    W=[]
    for t, in w:
        if not W or t-W[-1]>30000: W.append(t)
    print(k.suf,'at %.0f'%((k.end-k.start)/1000),'snow',k.snow and round(k.s(k.snow)),'sent',k.sent and round(k.s(k.sent)),'wipes',[round(k.s(t)) for t in W],'deaths',len(d),[(round(k.s(t)),k.members[g][0][:4],sp.name(s) if s else 'melee',an(a)[:16]) for t,g,s,a in d])
