"""The numbers of ours.txt and replay.txt, per archive run."""
import re,statistics as S,collections
g=collections.defaultdict(lambda:collections.defaultdict(list))
for l in open('replay.txt'):
    m=re.match(r'(i1903d. run \d) (\w+) first.*?end (\d+) \| cast (.*?) \| rule (.*?) \| haste gain (\d+)M -> (\d+)M',l)
    if not m: continue
    a=[float(x) for x in re.findall(r'(\d+)s/n',m[4])]; r=[float(x) for x in re.findall(r'(\d+)s/n',m[5])]; k=g[m[1]]
    k['a'].append(a[0]); k['r'].append(r[0]); k['na'].append(len(a)); k['nr'].append(len(r)); k['ga'].append(int(m[6])); k['gr'].append(int(m[7]))
for l in open('ours.txt'):
    m=re.match(r'(i1903d. run \d) ',l); k=g[m[1]]; k['miss'].append(0 if 'unused: none' in l else l.split('unused: ')[1].split(' |')[0].count(',')+1); p=[int(x) for x in re.findall(r'potions (\d+), cool',l)]; k['p1'].append(p[0])
print('run | parties | first cast median (worst), ours | first cast median (worst), rule | casts ours/rule | haste gain M ours/rule | fights ready and unused | first casts with 3+ potions within 10 s')
for n,k in g.items(): print(n,'|',len(k['a']),'|',f"{S.median(k['a']):.0f} ({max(k['a']):.0f})",'|',f"{S.median(k['r']):.0f} ({max(k['r']):.0f})",'|',sum(k['na']),'/',sum(k['nr']),'|',sum(k['ga']),'/',sum(k['gr']),'|',sum(k['miss']),'|',sum(x>=3 for x in k['p1']))
