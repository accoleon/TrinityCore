import pickle,sys
from collections import defaultdict
SP={250:'Blood',65:'Holy',71:'Arms',262:'Ele',261:'Sub'}
spells=set(map(int,sys.argv[2].split(',')))
for p in pickle.load(open(sys.argv[1]+'.pkl','rb')):
    r=[(round((t-p['a'])/1000,1),SP[p['pl'][g][0]],d['spell'],round((d['original'] or 0)/1e3),d['source_entry'],round(x,1),round(y,1)) for t,g,d,x,y in p['taken'] if d['spell'] in spells and d['original']]
    if len(sys.argv)>3: r=[x for x in r if x[1] in sys.argv[3].split(',')]
    if r:
        print('inst',p['inst'],p['enc'],p['res'],round((p['b']-p['a'])/1000),len(r))
        for x in r: print('   ',*x)
