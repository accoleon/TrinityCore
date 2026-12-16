import re,sys,collections
# usage: stacks.py Server.log  -> per instance: mean stacks per 20 s bucket, total stack-ticks, ticks
rx=re.compile(r'\[3421 t=([0-9.]+)s i(\d+)\] Eternal Venom tick on (\S+): (\d+) stack')
b=collections.defaultdict(lambda: collections.defaultdict(list))
for line in open(sys.argv[1],errors='replace'):
    m=rx.search(line)
    if m:
        t,i,n,s=float(m[1]),m[2],m[3],int(m[4]); b[i][int(t//20)*20].append(s)
for i in sorted(b):
    tot=sum(sum(v) for v in b[i].values()); n=sum(len(v) for v in b[i].values())
    print(f'i{i} ticks {n} stack-ticks {tot} mean {tot/n:.2f} |', ' '.join(f'{k}:{sum(v)/len(v):.2f}' for k,v in sorted(b[i].items())))
