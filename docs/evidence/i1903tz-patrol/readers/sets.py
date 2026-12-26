"""sets.py: from check-NAME.txt of the sets named: per route the keys, the keys the patrol joined, the keys with a summon as an unpulled creature's first target, those without a death to the cut, and the median of the totems a minute."""
import re,sys,statistics,collections
for n in sys.argv[1:]:
    R=collections.defaultdict(list)
    for l in open(f'check-{n}.txt'):
        m=re.match(r'(\S+) key \d+ (\S+) \+\d+ \| joins (.*?) \| first target a summon (.*?) \| totems a minute ([\d.]+) .*?\| deaths (\[.*?\])',l)
        if m: R[m[2]].append((m[1],m[3]!='[]',m[4]!='[]',float(m[5]),m[6]=='[]'))
    for r,v in R.items(): print(n,r,len(v),'keys | joined',sum(x[1] for x in v),[x[0] for x in v if x[1]],'| first target a summon',sum(x[2] for x in v),[x[0] for x in v if x[2]],'| without a death',sum(x[4] for x in v),'| totems a minute median',statistics.median(x[3] for x in v),sorted(x[3] for x in v))
