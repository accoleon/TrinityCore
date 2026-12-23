# picks of the tank whose threat reads 0 although it is the highest on the list
import pickle,re,glob
for f in sorted(glob.glob('pk/*/*.pkl')):
    P=pickle.load(open(f,'rb'));m=P['mem']
    for e in P['ev']:
        if (e[2],e[3])==('target','assist'):
            r=e[4].get('reason') or ''
            q=re.search(r"tank threat (\d+) of top (\d+) \('(\w+)'",r)
            if q and int(q[1])==0 and q[3].startswith('Kedrel') : print(f[-9:-4],round(e[0],2),m.get(e[1]),e[5] and (round(e[5]),round(e[6]),round(e[7],1) if len(e)>7 and e[7] else None),e[4]['target'],r[:200])
