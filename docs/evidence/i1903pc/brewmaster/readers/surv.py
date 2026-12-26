# How long the tank and its party live, and the health at which the tank's brews and Fortifying Brew were cast: python3 surv.py ARCHIVE.sqlite [SECONDS]
import sys,json
from aut import keys,N
end=int(sys.argv[2]) if len(sys.argv)>2 else 130
for d,inst,st,ru,g,M,k in keys(sys.argv[1].removesuffix('.sqlite')):
    G=','.join(map(str,M)); b=st+end*1000
    dead=[(round((t-st)/1000,1),M[x]) for t,x in d.execute(f'select t,guid from damage_taken where run_id=? and killed=1 and guid in({G}) and t between ? and ? order by t',(ru,st,b))]
    use=[]
    for t,y,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified','order') and t between ? and ? order by t",(ru,g,st,b)):
        j=json.loads(p); s=j.get('spell')
        if s in(119582,1241059,115399) and y!='order' or s==115203 and (y=='order' and j.get('state')=='landed'):
            h=d.execute('select 100*hp/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(ru,g,t)).fetchone()[0]
            use.append(f'{N[s]}@{(t-st)/1000:.0f}:{h}')
    print(inst,'tank',next((t for t,s in dead if s==268),'alive'),'| dead',dead,'|',' '.join(use))
