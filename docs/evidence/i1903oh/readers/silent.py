# every stretch over 2 s without a tank global in the stand (to its death or 125 s), with what the tank did; args: sqlite
from d import *; from sum import casts
GCD={121253,205523,100780,115181,1241059,322109,132578,322101,325153,116847,123986,115078,119381,322729,115203}
GCD-={115203}
def main():
    for k in keys():
        T=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
        died=min([e[0] for e in ev(k,['death','died'],0,200,T)] or [125]); end=min(died,125)
        stand=[e[0] for e in ev(k,['chain'],5,140,T) if e[5].get('result')=='stand']
        if not stand: print(k['name'],'no stand'); continue
        stand=stand[0]
        cs=[a for a,s in casts(k,T,stand-5,end) if s in GCD]+[(t-k['s'])/1000 for (t,) in c.execute("select distinct t from damage_done where run_id=? and guid=? and spell in(121253,205523,100780) and t between ? and ?",(k['run'],T,k['s']+int(stand*1000)-3000,k['s']+int(end*1000)))]
        cs=sorted([a for a in cs if a>=stand-2]+[end])
        for a,b in zip(cs,cs[1:]):
            if b-a<=2.3 or b<stand: continue
            E=ev(k,['tank_relief','cast','out_of_melee','aura','order','decision','controller_end','idle','walk'],a,b,T)
            R=C.Counter(); 
            for e in E:
                p=e[5]
                if e[3]=='tank_relief': R['relief:'+p['answer']]+=1
                elif e[3]=='cast' and p.get('what')=='not_cast': R['refused:%s(%s)%s'%(p['gate'],p['spell'],p.get('why') or '')]+=1
                elif e[3]=='out_of_melee' and p.get('what') in('out','closed'): R['melee:'+p['what']]+=1
                elif e[3]=='order' and p['kind'] in('place','tank','relief','stop','kick') and p['state'] in('issued','fired'): R['order:%s %s %s'%(p['kind'],p['state'],p.get('need') or '')]+=1
            pos=c.execute("select x,y,flags,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t",(k['run'],T,k['s']+int(a*1000),k['s']+int(b*1000))).fetchall()
            yd=sum(((q[0]-p[0])**2+(q[1]-p[1])**2)**.5 for p,q in zip(pos,pos[1:]))
            print(k['name'],'%.1f-%.1f (%.1f)'%(a,b,b-a),'moved %.0f'%yd,dict(R))
main()
