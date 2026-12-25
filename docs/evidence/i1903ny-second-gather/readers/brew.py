"""Leg Sweep and Lay on Hands around a tank's death: orders, casts and refusals in the 20 s before. python3 brew.py <archive> <run>"""
from base import *
c=open_db(sys.argv[1]); run=int(sys.argv[2])
for n,i,s,rt,M in keys(c,run):
    tank=[g for g in M if M[g][2]=='tank'][0]
    for ft,g,ready in falls(c,run,s,M,300):
        if g!=tank: continue
        print(rt[4:],n,'tank',M[g][1],'falls at %.1f'%((ft-s)/1000)); seen=set()
        for x,who,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and (payload like '%119381%' or payload like '%\"spell\":633%' or payload like '%Leg Sweep%' or payload like '%Lay on Hands%') order by t",(run,i,ft-20000,ft+500)):
            j=json.loads(p); k=(ty,who,j.get('state'),j.get('reason') or j.get('why') or j.get('result') or j.get('gate'))
            if k in seen or ty in('aura',): continue
            seen.add(k); print('    %+.1f'%((x-ft)/1000),M.get(who,('?','?','?'))[1],ty,j.get('kind',''),j.get('spell'),*(str(z)[:50] for z in k[2:]))
    sw=c.execute("select t,guid from event_row where run_id=? and instance_id=? and type in('cast_verified','cast_unverified') and json_extract(payload,'$.spell') in (119381,633) and t<?",(run,i,s+300000)).fetchall()
    if sw: print(rt[4:],n,'casts of the two at',[(round((x-s)/1000),M.get(g,('?','?'))[1]) for x,g in sw])
