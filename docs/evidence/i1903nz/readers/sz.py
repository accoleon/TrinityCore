import json,collections as C,statistics as st
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
O=json.load(open(W+'ours.json'));R=json.load(open(W+'retail.json'))
MODS=1.9392999410629272*1.621000051498413; UNIT=308506.65625*MODS/100; DPS=6855.703125*MODS
lvl=lambda k:1+round((1.07**(min(k,10)-1)*1.1**max(k-10,0)-1)*100)/100
SP={1311572:(2.5*2*DPS,1.2),1246847:(20*UNIT,1.2),1240280:(40*UNIT,1.2),1247030:(35*UNIT,1.2),1246957:(3*UNIT,1.2),1238439:(3.5*UNIT,1.2),1297699:(4*UNIT,1.2),1297701:(8*UNIT,1.2),1241214:(12*UNIT,1.2),1246687:(12*UNIT,1.2),1297778:(20*UNIT,1.2),1246825:(3.75*UNIT,1),1238725:(4*UNIT,1.2),1239871:(5*UNIT,1.2),1296519:(2.5*UNIT,1.2),1241464:(4*UNIT,1.2),1265400:(7*UNIT,1.2)}
for s,(b,f) in SP.items():
    r=C.defaultdict(list)
    for n,D in(('ours',O),('ret',R)):
        for x in D['units']:
            T=D['runs'][x['run']]['tank']
            if n=='ret' and x['level']<10: continue
            for h in x['hits']:
                if h[1]==s and h[7] and (h[10] if n=='ours' else h[4]):
                    if n=='ret' and h[7]!=1: continue
                    w='tank' if h[3]==T else 'other'
                    r[n,w].append((h[10] if n=='ours' else h[4])/(b*f*lvl(x['level'])))
                    if n=='ret': r['ret landed',w].append((h[5]+h[6])/(b*f*lvl(x['level'])))
    print(s,{k:(round(st.median(v),2),len(v)) for k,v in r.items()})
sw=[];sw2=[]
MOD={241808:5,241813:3,241816:3,241874:2,241876:3,241911:3}
for x in O['units']:
    if x['entry'] in MOD:
        T=O['runs'][x['run']]['tank']
        for h in x['hits']:
            if h[1]==1 and h[7]==1 and h[10] and h[3]==T: sw.append(h[10]/(MOD[x['entry']]*2*DPS*1.2*lvl(x['level'])))
rr=[]
M=json.load(open(W+'more.json'))
for x in R['units']:
    if x['entry'] in MOD and x['level']>=18 and M[R['runs'][x['run']]['code']]['players'].get(str(R['runs'][x['run']]['tank']),[0,0])[1]=='DeathKnight':
        for h in x['hits']:
            if h[1]==1 and h[7]==1 and h[4]: rr.append((h[5]+h[6])/(MOD[x['entry']]*2*DPS*1.2*lvl(x['level'])))
q=lambda v,p:sorted(v)[int(p*(len(v)-1))]
print('swing after armor+dr over base: ours',[round(q(sw,p),2) for p in(.1,.5,.9)],len(sw),'retail DK landed+absorbed',[round(q(rr,p),2) for p in(.1,.5,.9)],len(rr))
print('entries retail not in ours', C.Counter((x['entry'],x.get('name')) for x in R['units'] if x['level']>=18 and x['entry'] not in {y['entry'] for y in O['units']}).most_common(40))
print('entries ours not retail', C.Counter(x['entry'] for x in O['units'] if x['entry'] not in {y['entry'] for y in R['units']}).most_common(40))
