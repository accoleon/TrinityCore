import pickle,collections as Co
R=pickle.load(open('refa.pkl','rb'))
for x,r in R.items():
    for g,i in r['players'].items():
        if not i['spec'].endswith('Arms'): continue
        D=[d for d in r['damage'] if d[1]==g]; C=[c for c in r['casts'] if c[1]==g and c[2]=='cast']
        q=lambda sp:sorted({round(d[0],1) for d in D if d[2]==sp})
        cl=Co.defaultdict(set)
        for d in D:
            if d[2]==845: cl[round(d[0],1)].add(d[3])
        S=q(1464);H=q(1269383); k=Co.Counter()
        for t,v in cl.items():
            h=any(.2<u-t<.9 for u in H); s=any(.2<u-t<.9 for u in S)
            k[('3+' if len(v)>=3 else '<3','HS' if h else 'Slam' if s else 'none')]+=1
        n=Co.Counter(c[4] for c in C)
        zero=Co.Counter((d[2],d[6]) for d in D if d[2] in(1464,1269383,845) )
        print(x,r['level'],len(D),'cleave->',dict(k),'casts',{a:n[a] for a in('Slam','Heroic Strike','Cleave','Overpower','Execute','Mortal Strike','Bladestorm','Colossus Smash','Avatar')},'HS',len(H),'Slam',len(S), dict(zero))
