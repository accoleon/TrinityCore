import pickle,collections
S=pickle.load(open('state.pkl','rb'))
def noav(z): return z['avheal'] is None or z['avheal'][0]>9.5
N=[z for z in S if noav(z) and z['m1'] is not None]
def why(z):
    C=[c for c in z['casts'] if c[0]<0]
    if not C: return 'healer casts nothing in 10 s'
    if (z['dist'] or 0)>40: return 'farther than 40 yd'
    L=[c for c in C if c[0]>-7]
    if not L: return 'healer casts nothing in 7 s'
    return 'healer casts, in reach'
G=collections.defaultdict(list)
for z in N: G[why(z)].append(z)
for k,v in G.items(): print(k,len(v),'dead',sum(z['dead'] for z in v),'left',sum(1 for z in v if z['logged'] and not z['saved']))
R=[z for z in N if why(z)=='healer casts, in reach']
NM={188443:'Chain Lightning',188196:'Lightning Bolt',470411:'Flame Shock',51505:'Lava Burst',61295:'Riptide',77472:'Healing Wave',1064:'Chain Heal',77130:'Purify Spirit',5394:'Healing Stream',1267068:'Stormstream',444995:'Surging Totem',73685:'Unleash Life',108287:'Totemic Projection',378081:"Nature's Swiftness",98008:'Spirit Link',108280:'Healing Tide'}
c=collections.Counter(NM.get(s,s) for z in R for t,s,n in z['casts'] if -7<=t<0); n=len(R); print('casts per member-cast in 7 s before (member without Vigor)',[(k,round(v/n,2)) for k,v in c.most_common(14)])
F=collections.defaultdict(list)
for z in S: F[(z['set'],z['run'],z['party'],z['t0'])].append(z)
print('Feasts',len(F))
for lab,a,b in (('10-7',-10,-7),('7-2.5',-7,-2.5),('2.5-0',-2.5,0),('0-5',0,5)):
    c=collections.Counter(NM.get(s,s) for v in F.values() for t,s,n in v[0]['casts'] if a<=t<b); print(lab,[(k,round(v/len(F),2)) for k,v in c.most_common(12)])
av=[sum(not noav(z) for z in v)/len(v) for v in F.values()]; print('Feasts with every non-tank member on Vigor',sum(a==1 for a in av)/len(av),'share of members',sum(av)/len(av))
for d in('dd','df','dn'):
    L=[z for z in S if z['set']==d and z['m1']]; print(d,'without',round(sum(noav(z) for z in L)/len(L),2))
# start low
big=[z for z in S if z['h1'] and z['m1'] and z['h1']/z['m1']<.85]; print('low',len(big),'dead',sum(z['dead'] for z in big),collections.Counter((p[0],p[1]) for z in big for p in z['pre']).most_common(8))
