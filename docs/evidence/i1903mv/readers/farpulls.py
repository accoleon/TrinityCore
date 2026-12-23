"""farpulls.py PICKLES GAPS: every stretch without a fight (gaps.txt), the rule that, over the whole fight
before it, last refused the next pull beside the fight
before it, that pull's distance, and the seconds another OverlapPullYards would free (the whole stretch: an upper bound)."""
import sys,pickle,re,collections as C
K=('aa','ca','cb');g=C.defaultdict(list);k=None
for l in open(sys.argv[2]):
    if l.startswith('=='):k=l.split()[1];boss=[int(x) for x in re.findall(r', (\d+)\)',l)];continue
    m=re.match(r'(\d+)-(\d+) (\d+)s walk (\d+) wait (\d+) rec (\d+)',l)
    if m:g[k].append((*map(int,m.groups()),boss))
for k in K:
    p=pickle.load(open(f'{sys.argv[1]}/{k}.pkl','rb'));sums=C.Counter();S=C.Counter();prev=0
    for a,b,n,w,wt,rec,boss in g[k]:
        after=any(abs(a-x)<=3 for x in boss)
        q=[e for e in p['ev'] if e[2:4]==('pull','leftover') and prev<=e[0]<=a+1 and e[4]['result']=='refused' and e[4].get('why')not in('not_asked',)]
        far=[e for e in q if e[4].get('why','').endswith(':far')]
        q=[e for e in q if ':' in e[4].get('why','')] or q
        d=q[-1][4] if q else {}
        why=d.get('why','-');yd=d.get('beside_yd') or 0
        cls='start' if a<5 else 'after boss' if after else why
        print(f'{k} {a:5}-{b:<5}{n:4} s walk {w:3} {cls:28} {yd:6.0f} yd')
        S[cls]+=n;prev=b
        if cls.endswith(':far'):
            for lim in(130,150,175,210,280):
                if yd and yd<=lim:sums[lim]+=n
    print(k,'by last rule',S.most_common(),'\n',k,'far, freed by a limit of',dict(sums))
