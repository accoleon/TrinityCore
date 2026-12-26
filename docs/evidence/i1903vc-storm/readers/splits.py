"""splits.py SET..: from ourstorm-SET.pkl, the storms that find creatures in a fight and in which living members took different shelters, with the yards between the members' shelter users and the tank, and the medians of the seconds outside."""
import pickle,sys,collections as C
for s in sys.argv[1:]:
    R=[r for r in pickle.load(open(f'/home/accoleon/wowmidnight-runtime/i1903vc-work/ourstorm-{s}.pkl','rb')) if r['at0']]
    sp=[r for r in R if len({v for m,v in r['idx'].items() if v and m not in [d if isinstance(d,str) else d[0] for d in r['dead']]})>1]
    far=[r for r in sp if any(x>40 for x in r['apart'].values())]
    print(f"{s}: storms {len(R)}, different shelters {len(sp)}, of these a member over 40 yd from the tank {len(far)}; ends of the draw {dict(C.Counter(str(r['act']).split(' ')[0][:14] for r in R))}")
    for r in sp: print('   ',r['run'],r['route'],f"storm at {float(r['w']):.0f}",r['idx'],'apart',r['apart'],'outside',r['out'],'dead',r['dead'])
