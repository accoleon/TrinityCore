import pickle,sys
D=sys.argv[1];keys=sys.argv[2].split(',')
for k in keys:
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));o=[]
    for e in P['ev']:
        p=e[4]
        if e[2]=='pull' and e[3]=='pull' and p.get('result') in('pulling','cleared'):
            if p['result']=='pulling': o.append(f"{e[0]:.0f}P{p.get('pull_n')}:{p.get('name','')[:12]}/{p.get('pack')}")
            else: o.append(f"{e[0]:.0f}clr k{p.get('kills')} d{p.get('deaths')}")
        elif e[2]=='encounter' and e[3] in('start','end','kill','wipe','engage','state'): o.append(f"{e[0]:.0f}[{e[3]} {p.get('name') or p.get('boss') or p.get('entry')} {p.get('result','')}]")
        elif e[2] in('run','lfg') and e[3] in('boss','encounter','boss_kill','death'): o.append(f"{e[0]:.0f}[{e[3]} {str(p.get('name') or p.get('entry') or '')[:14]} {p.get('result','')}]")
    print(k,' | '.join(o));print()
