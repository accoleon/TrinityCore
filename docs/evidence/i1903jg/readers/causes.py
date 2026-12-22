"""causes.py PARTIES.txt..: deaths to 600 s of each wave's heartsum.py output, by killing spell and by key level"""
import re,sys,collections as C
N={'1247030':'Poison Spear 1247030','1246957':'Primal Echo 1246957','1246847':'Shoot 1246847','1297778':'Arc Lightning 1297778','1246687':'Lightning Bolt 1246687','1247366':'Earthquake 1247366/7','1247367':'Earthquake 1247366/7','1309931':'Volatile Flames 1309931','0':'melee'}
T={}; W=sys.argv[1:]
for i,f in enumerate(W):
    for l in open(f):
        m=re.match(r'(\w\w) \+(\d+)',l)
        if not m: continue
        for t,sp in re.findall(r'(\d+)[A-Z]:(\d+)@',l.split('| deaths')[1]):
            if int(t)<=600: T.setdefault(N.get(sp,'other'),C.Counter())[i,m[2]]+=1
print('| killing spell | '+' | '.join(f"{w.split('/')[-1].split('-')[0]} +20 | +24" for w in W)+' |'); print('|---|'+'---|'*(2*len(W)))
for k,v in sorted(T.items(),key=lambda q:-sum(q[1].values())): print(f'| {k} | '+' | '.join(f"{v[i,'20']} | {v[i,'24']}" for i in range(len(W)))+' |')
print('| all | '+' | '.join(f"{sum(v[i,'20'] for v in T.values())} | {sum(v[i,'24'] for v in T.values())}" for i in range(len(W)))+' |')
