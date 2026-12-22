"""spirit.py: the first stand with the Spirit of Hunger, second 0 the stand; Arms' casts, hits and majors of the log beside the twelve parties of the last stored wave"""
import pickle,glob,collections as C,statistics as st
f=lambda n: glob.glob('**/'+n,recursive=True)[0]
R=pickle.load(open(f('ref.pkl'),'rb')); Q=pickle.load(open(f('q_h.pkl'),'rb'))
N={12294:'Mortal Strike',281000:'Execute',1269383:'Heroic Strike',7384:'Overpower',845:'Cleave',1464:'Slam',167105:'Colossus Smash',446035:'Bladestorm',260708:'Sweeping Strikes',107574:'Avatar',100:'Charge',1295132:'potion',107570:'Storm Bolt'}
G={12294,281000,7384,845,1269383,1464,167105,446035,260708,202168,107570,57755}
big=C.Counter()
for z in R['done']: 
    if z[1]=='Arms' and 0<=z[0]<=31: big[z[4]]+=z[3]
print('log, Arms damage by creature 0..31 s',big.most_common(5)); SP=big.most_common(1)[0][0]
def look(P,lo=0,hi=20):
    c=[z for z in P['casts'] if z[1]=='Arms' and lo-3<=z[0]<=hi+20]; bs=[z[0] for z in c if z[2]==446035]
    c=[z for z in c if not(z[2]==12294 and any(.2<z[0]-b<4.7 for b in bs) )]
    g=sorted({round(z[0],2) for z in c if z[2] in G and lo<=z[0]<=hi}); d=[z for z in P['done'] if z[1]=='Arms' and lo<=z[0]<=hi]
    return dict(press=C.Counter(N.get(z[2]) for z in c if lo<=z[0]<=hi and z[2] in N),n=len(g),dmg=sum(z[3] for z in d)/1e6,sp=sum(z[3] for z in d if z[4]==SP)/1e6,first={n:next((round(z[0],1) for z in c if z[2]==i),None) for i,n in N.items() if i in(107574,167105,446035)},bs=[round(b,1) for b in bs],hit=C.Counter(z[2] for z in d),gaps=[(round(a,1),round(b-a,1)) for a,b in zip(g,g[1:]) if b-a>1.7 and not any(abs(a-x)<.1 for x in bs)])
for lo,hi in((0,20),(0,31)):
    r=look(R,lo,hi); O={k:look(P,lo,hi) for k,P in Q.items()}
    live={k:o for k,o in O.items() if max([z[0] for z in Q[k]['casts'] if z[1]=='Arms'] or [0])>31}
    print(f'== {lo}..{hi} s; log: {r["n"]} globals, {r["dmg"]:.1f} M, on the Spirit {r["sp"]:.1f} M; ours ({len(live)} of {len(O)} still casting at 31 s): {st.mean(o["n"] for o in live.values()):.1f} globals, {st.mean(o["dmg"] for o in live.values()):.1f} M, on the Spirit {st.mean(o["sp"] for o in live.values()):.1f} M')
    print('presses log',dict(r['press'])); print('presses ours',{n:round(sum(o['press'][n] for o in live.values())/len(live),1) for n in N.values()})
    for i,n in((50622,'Bladestorm hits'),(12294,'Mortal Strike hits'),(260798,'Execute hits'),(446005,'Reap the Storm hits'),(845,'Cleave hits'),(445579,"Slayer's Strike hits")): print('  ',n,r['hit'][i],round(sum(o['hit'][i] for o in live.values())/len(live),1))
print('log',r['first'],'Bladestorms',r['bs'],'gaps',r['gaps'])
for k,o in live.items(): print(k,round(o['dmg'],1),'M',o['first'],'Bladestorms',o['bs'],'gaps',o['gaps'])
print('log casts',[(round(z[0],1),N[z[2]]) for z in R['casts'] if z[1]=='Arms' and -8<=z[0]<=21 and z[2] in N])
