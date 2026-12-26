"""errsum.py USES.json...: what errlog.py and errours.py found, by kind"""
import json,sys,statistics as S
for f in sys.argv[1:]:
    U=json.load(open(f)); print(f, len(U),'uses')
    for w in('berry','barrel','pool','urn'):
        u=[x for x in U if x['what']==w]
        if not u: continue
        c=lambda g:sum(1 for x in u if g(x)); D=lambda k:[x[k] for x in u if x[k] is not None]
        q=lambda v:(f"{S.median(v):.0f} yd, 90% {sorted(v)[int(.9*(len(v)-1))]:.0f}, max {max(v):.0f}" if v else '-')
        ic=[x for x in u if x['own_strikes'] or x['struck']]
        print(f" {w}: {len(u)}; user in a fight itself {len(ic)}, struck {c(lambda x:x['struck'])}; party fighting without it {c(lambda x:x['party_fighting'] and not(x['own_strikes'] or x['struck']))}; tank {q(D('tank'))}; healer {q(D('heal'))}")
        fd=[x['tank'] for x in ic if x['tank'] is not None]; print(f"    in a fight itself: tank {q(fd)}; farther than 40 yd from the tank {sum(d>40 for d in fd)}")
        fd=[x['tank'] for x in u if x['party_fighting'] and x['tank'] is not None]; print(f"    party in a fight ({len(fd)}): tank {q(fd)}; farther than 40 yd {sum(d>40 for d in fd)}, 60 yd {sum(d>60 for d in fd)}")
        print(f"    on the trip beyond 30 yd: strikes creatures {c(lambda x:x['trip_targets'])}, is struck {c(lambda x:x['followers'])}, first blow of the party on a creature {c(lambda x:x['wakes'])} {[ (x['log'],x['t'],x['wakes']) for x in u if x['wakes']][:8]}")
