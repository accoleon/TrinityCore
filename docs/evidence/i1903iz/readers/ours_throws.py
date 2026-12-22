"""ours_throws.py THROWS.txt NAME=DB:RUN ...: throws of ours (+24 pulls of The Hoardmonger) beside the references: hits a Supplies, a wave, a member, share of maximum health by spec, sums within 6 s."""
import sys,json,sqlite3,collections as C,statistics as st
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); from ref_stat import parse
SPEC={'Viad':'Tank','Kuko':'Healer','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
med=lambda v:st.median(v) if v else float('nan')
def level_of(c,run):
    L={}
    for p, in c.execute("select payload from event where run_id=? and feature='run' and type='keystone'",(run,)):
        d=json.loads(p)
        if 'level' in d:L[d['instance_id']]=d['level']
    return L
def pulls(spec):
    db,run=spec.split(':');run=int(run);c=sqlite3.connect(f'file:{db}?mode=ro',uri=True);L=level_of(c,run);seen=set()
    for enc,inst,o,z,res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
        if L.get(inst)!=24 or not z: continue
        nth=1 if inst not in seen else 2; seen.add(inst)
        who=dict(c.execute('select guid,name from encounter_player where encounter=?',(enc,)).fetchall());role={g:SPEC[n[:4]] for g,n in who.items()};q=','.join(map(str,who))
        died=[((t-o)/1000,role[g]) for g,t in c.execute('select guid,t_ms from encounter_death where encounter=?',(enc,)) if g in role]
        T=[]
        for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and t between ? and ? and guid in({q}) and type='taken' and payload like '%\"spell\":1234734%' order by t",(run,o,z+9000)):
            d=json.loads(p);T.append(((t-o)/1000,role[g],d))
        yield dict(party=next(iter(who.values()))[-2:],nth=nth,res=res,dur=(z-o)/1000,T=T,died=died,enc=enc,o=o,run=run,who=who,role=role,c=c)
def show(name,sup):  # sup: list of Supplies: list of (t,who,taken,absorbed,unmit)
    n=len(sup);H=C.Counter();S6=[];S6r=[]
    print(f'== {name}: {n} whole Supplies, hits a Supplies {sum(map(len,sup))/n:.2f}')
    by=C.defaultdict(list)
    for s in sup:
        for w in {h[1] for h in s}:
            v=[h for h in s if h[1]==w];H[len(v)]+=1
            if w!='Tank' and w!='tank': S6.append(sum(h[2] for h in v)); 
        for h in s: by[h[1]].append(h)
    print('  hits on one member in one Supplies (those hit):',dict(sorted(H.items())),f"; taken by one member (not the Tank) in one Supplies, share of max: median {med(S6):.2f}, over 0.8 {sum(x>.8 for x in S6)}, over 1.0 {sum(x>1 for x in S6)}, over 1.2 {sum(x>1.2 for x in S6)}, of {len(S6)}, most {max(S6):.2f}")
    for k,v in by.items(): 
        x=sorted(h[2]+h[3] for h in v); print(f"    {k:7} n {len(v):3} taken+absorbed med {med(x):.2f} p10 {x[len(x)//10]:.2f} p90 {x[len(x)*9//10]:.2f} max {x[-1]:.2f}; taken med {med([h[2] for h in v]):.2f}")
if __name__=='__main__':
    for r in parse(sys.argv[1]):
        show(r['n'],[[(h['t'],h['who'],h['amt'],h['ab'],h['unm']) for h in s] for s in r['S'] if s])
    for a in sys.argv[2:]:
        name,spec=a.split('=');sup=[];out=C.Counter()
        for p in pulls(spec):
            cur=[];last=-99
            for t,w,d in p['T']:
                out[d['outcome']]+=1
                if t-last>10 and cur: sup.append(cur);cur=[]
                last=t
                if d['outcome'] in('reflect','immune'): continue
                cur.append((t,w,d['health_removed']/d['max_hp'],d['absorbed']/d['max_hp'],d['original']/d['max_hp']))
            if cur: sup.append(cur)
        print(out);show(name,sup)
