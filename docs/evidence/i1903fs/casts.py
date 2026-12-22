import pickle,collections,sys,json
O=pickle.load(open('/tmp/fs/both.pkl','rb'))
N={1064:'Chain Heal',77472:'Healing Wave',61295:'Riptide',73685:'Unleash Life',5394:'Healing Stream',1267068:'Stormstream',444995:'Surging Totem',108287:'Totemic Projection',378081:"Nature's Swift",188443:'Chain Lightning',188196:'Lightning Bolt',51505:'Lava Burst',470411:'Flame Shock',77130:'Purify Spirit',98008:'Spirit Link',108280:'Healing Tide',114052:'Ascendance',57994:'Wind Shear',108271:'Astral Shift',58875:'Spirit Walk',79206:"Spiritwalker's",2645:'Ghost Wolf',383013:'Poison Cleansing',192058:'Capacitor',51490:'Thunderstorm',8143:'Tremor',192077:'Wind Rush',974:'Earth Shield',8004:'Healing Surge'}
def loss5(o): # mean loss of 10 s around
    v=[a+b for a,b in o['loss']]; return [sum(v[max(0,s-5):s+5])/max(1,len(v[max(0,s-5):s+5])) for s in range(len(v))]
def key(o): return 'ref '+o['label'] if o['set']=='ref' else 'ours'
B=((0,1e5),(1e5,2e5),(2e5,3e5),(3e5,5e5),(5e5,9e9))
tab=collections.defaultdict(collections.Counter); sec=collections.Counter(); busy=collections.Counter(); eff=collections.Counter(); raw=collections.Counter()
for o in O:
    if o['mx']<7: continue
    l=loss5(o); hd=[(t) for t,m in o['dead'] if m==o['h']]; hd=hd[0] if hd else 1e9
    b=[None]*len(l)
    for s in range(len(l)):
        if s<len(o['alive']) and o['alive'][s]>=7 and s<hd:
            b[s]=next(i for i,(x,y) in enumerate(B) if x<=l[s]<y); sec[key(o),b[s]]+=1
    for a,z,sp in o['casts']:
        s=int(a)
        if 0<=s<len(b) and b[s] is not None: tab[key(o),b[s]][N.get(sp,sp)]+=1
    for h in o['heals']:
        s=int(h[0])
        if 0<=s<len(b) and b[s] is not None: eff[key(o),b[s]]+=h[3]; raw[key(o),b[s]]+=h[3]+h[4]
K=['ref +24','ref +25','ref +22','ours']
names=[n for n,_ in sum(tab.values(),collections.Counter()).most_common(26)]
for i in range(5):
    print('loss',B[i],'seconds',{k:sec[k,i] for k in K},'eff',{k:round(eff[k,i]/max(1,sec[k,i])/1e3) for k in K},'raw',{k:round(raw[k,i]/max(1,sec[k,i])/1e3) for k in K})
print('casts a minute; per loss bin: '+' / '.join(K))
for n in names: print(f'{str(n):20s}',' | '.join('/'.join(f'{60*tab[k,i][n]/sec[k,i]:5.1f}' if sec[k,i] else '    -' for k in K) for i in range(5)))
print('all'.ljust(20),' | '.join('/'.join(f'{60*sum(tab[k,i].values())/sec[k,i]:5.1f}' if sec[k,i] else '    -' for k in K) for i in range(5)))
