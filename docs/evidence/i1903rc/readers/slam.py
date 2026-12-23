import sys, collections as C; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
hit=C.Counter(); prj=C.Counter(); use=C.Counter(); k=C.Counter()
for d in ('/tmp/rc/pz','/tmp/rc/pr'):
    for P in mj.load(d):
        for x in [x for x in P["enc"] if x[0]=="Nalorakk"]:
            for e in P['ev']:
                if not x[1]<e[0]<=x[2]+1: continue
                y=e[4]; s=P['mem'].get(e[1],'?')
                if e[2:4]==('damage','taken') and y['spell'] in(1297797,1297793,1243408,1242887): hit[y['spell'],s]+=1; k[y['spell'],s]+=y['killed']
                if e[3]=='defensive_hit': prj[y['driver_spell'],s,'covered' if y.get('covered') else '']+=1; 
                if e[3]=='defensive_hit' and y.get('spell'): use[y['driver_spell'],s,y['spell']]+=1
print('hits',sorted(hit.items())); print('kills',{a:b for a,b in k.items() if b})
print('1297797 projections',{a:b for a,b in prj.items() if a[0]==1297797}); print('orders for it',{a:b for a,b in use.items() if a[0]==1297797}); print('orders for 1297792/3',{a:b for a,b in use.items() if a[0] in(1297792,1297793)}); print('for maul',{a:b for a,b in use.items() if a[0] in(1242887,1242860)})
