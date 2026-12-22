"""Our Ferals' cast order round the first stand. tl.py PKL [PARTY]"""
import pickle,sys,json
N={5217:'TF',102543:'INC',1822:'Rake',106785:'Swipe',213764:'Swipe',285381:'PW',22568:'FB',441591:'Rav',1243807:'Frantic',5221:'Shred',5487:'BEAR',768:'CAT',22842:'FR',2908:'Soothe',2782:'RemC',1079:'Rip',1126:'MotW',1261867:'HotW',102547:'Prowl',5215:'Prowl',93985:'kick',106839:'kick',22812:'Bark',61336:'SI',252216:'Dash',1297761:'TRINK',274837:'Frantic'}
ST={'ub':35.6,'ue':32.2,'uc':36.2,'ua':39.1,'ud':33.8}
if __name__=='__main__':
  K=pickle.load(open(sys.argv[1],'rb'))
  for k in K.values():
    if len(sys.argv)>2 and k['name']!=sys.argv[2]: continue
    st=ST.get(k['name'],35); f=[g for g,s in k['members'].items() if s=='Feral'][0]
    print('==',k['name'],'stand',st)
    al={}
    for q,g,ty,x,y,d in k['rows']:
        if ty=='damage.done' and d['target_entry']: al.setdefault(int(q),set()).add(d['target_guid'])
    last=None
    for q,g,ty,x,y,d in k['rows']:
        if g!=f or not st-12<=q<=st+42: continue
        if ty in('rotation.cast_verified','rotation.cast_unverified'):
            t=q-d.get('read_ms',300)/1000
            print('%6.1f %-7s e=%s n=%d %s'%(t-st,N.get(d['spell'],d['spell']),d.get('power_before'),len(al.get(int(t),())|al.get(int(t)+1,set())),'' if ty.endswith('_verified') else 'UNV '+d['why'][:30]))
        elif ty in('rotation.cast_refused','rotation.not_cast','consumable.used','trinket.used','metrics.idle_gap'):
            print('%6.1f    - %s %s'%(q-st,ty,{a:b for a,b in d.items() if a in('spell','result','power_now','name','gap_ms','why','line')}))
