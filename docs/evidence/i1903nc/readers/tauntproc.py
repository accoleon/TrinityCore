"""tauntproc.py PICKLES: draws of the tank by its taunt: item strikes (1310209, 1310088, 1286970) of the tank on the drawn creature within 0.1 s, when no other hit of the tank landed on it at that instant."""
import pickle,os,sys
n=k=0
for f in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(sys.argv[1]+'/'+f,'rb')); tank=[g for g,m in P['mem'].items() if m in('Blood','Brewmaster')][0]
    H=[e for e in P['ev'] if e[1]==tank and e[2]=='damage' and e[3]=='done']
    for d in P['ev']:
        if not(d[2]=='pull' and d[3]=='chain' and d[4].get('result')=='draw'): continue
        near=[h for h in H if -.03<=h[0]-d[0]<.1 and h[4].get('target')==d[4].get('name')]
        n+=1; it=[h[4]['spell'] for h in near if h[4].get('spell') in(1310209,1310088,1286970)]; ot=[h[4].get('spell') for h in near if h[4].get('spell') not in(1310209,1310088,1286970)]
        if it: k+=not ot; print(P['s'],round(d[0],2),d[4].get('name'),'items',it,'other hits',ot)
print('draws',n,'with an item strike and no other hit',k)
