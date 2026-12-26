"""sums.py: the storms of logstorm.pkl and ourstorm.pkl beside each other, those that find creatures in a fight and, apart, those on the ridge (the tank north of y -5450 at the announcement or 6 s into it)."""
import pickle,statistics as S,collections as C
W='/home/accoleon/wowmidnight-runtime/i1903vc-work/'
import sys
L=pickle.load(open(W+'logstorm.pkl','rb'));O=[]
for s in sys.argv[1:]: O+=pickle.load(open(W+f'ourstorm-{s}.pkl','rb'))
ridge=lambda r:any(p and p[1]>-5450 and p[0]<4600 for p in(r['at0'],r['at6']))
squall=lambda r:r['at6'] and r['at6'][1]>-5325 and r['at6'][0]<4560
md=lambda v:f'{S.median(v):.1f}' if v else '-'
def line(n,R):
    f=[r for r in R if r['fights']]
    print(f"{n:34} storms {len(R):3} with a fight {len(f):3} | under it, medians: creatures {md([r['fights'] for r in f])}, met {md([len(r['met']) for r in f])}, dealt {md([r['dps'] for r in f])} M/s (before {md([r['pre'] for r in f])}), longest without a blow {md([r['gap'][0] for r in f])} s, creatures from the tank {md([x for r in f for x in r['cy']])} yd, tank goes {md([r['gone'] for r in f])} yd | seconds outside a member {md([x for r in f for x in r['out'].values()])}, ticks a storm {md([sum(d[1] for d in r['dmg'].values()) for r in f])}")
for name,R in [('logs',L)]+[(s,[r for r in O if r['set']==s]) for s in sys.argv[1:]]:
    line(name+' snow field',[r for r in R if not ridge(r)]);line(name+' ridge before the Squall',[r for r in R if ridge(r) and not squall(r)]);line(name+' at the Squall',[r for r in R if ridge(r) and squall(r)])
