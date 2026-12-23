"""car.py WORK SET...: every creature that lived beside a boss of the Den of Nalorakk (10 s or more after the first damage on that boss): seconds it lived from there (- : to the end of the fight), its health when the boss was struck
first, the damage on it by 30 s windows, what the party took from it a second."""
import sys,os,collections as C
sys.dont_write_bytecode=True;sys.path.insert(0,os.environ.get('MJ','/tmp/i1903qm/r/docs/evidence/i1903qf/readers'))
import mj
BOSS=dict(b.split(':') for b in os.environ['BOSS'].split(','));BOSS={int(k):v for k,v in BOSS.items()}
low=lambda u:int(str(u).split('-')[-1],16) if '-' in str(u) else int(u)
for s in sys.argv[2:]:
    for P in mj.load(sys.argv[1]+'/'+s):
        hit=[];done=C.defaultdict(list);tak=C.defaultdict(list);kill={};hp={};ent={}
        for t,g,f,y,d,x,z in P['ev']:
            if f=='damage' and y=='done' and d.get('target_entry') and g in P['mem']:
                e=d['target_entry']
                if e in BOSS: hit.append((t,e))
                u=d.get('target_guid')
                if u is not None: u=low(u);done[u].append((t,d['amount']));ent[u]=e
                if d.get('killed'):kill[u]=t
            elif f=='damage' and y=='taken':
                u=d.get('attacker_guid') or d.get('source_guid')
                e=d.get('attacker_entry') or d.get('source_entry')
                tak[e].append((t,(d.get('amount') or 0)+(d.get('absorbed') or 0),d.get('spell')))
        w=[]
        for t,e in hit:
            if w and w[-1][2]==e and t-w[-1][1]<25:w[-1][1]=t
            else:w.append([t,t,e])
        for a,b,e in w:
            if b-a<25:continue
            for u,l in done.items():
                if ent[u] in BOSS or ent[u]in(244759,244696,245567):continue
                n=[x for x in l if a-3<=x[0]<=b]
                pre=[x for x in l if x[0]<a]
                if not n or not pre and n[0][0]>a+15:continue
                end=kill.get(u); 
                if end and end<a+10:continue
                win=[round(sum(v for t,v in n if a+i*30<=t<a+i*30+30)/1e6,1) for i in range(min(5,int((b-a)//30)+1))]
                stop=min(end or b,b);T=[x for x in tak.get(ent[u],[]) if a<=x[0]<=stop]
                c=C.Counter()
                for t,v,sp in T:c[sp]+=v
                print(s,P['s'],P['lv'],BOSS[e],f'boss {a:.0f}-{b:.0f}',ent[u],u,'lived',round(end-a) if end else '-','total',round(sum(v for _,v in l)/1e6,1),'by30',win,'party took/s of its entry',round(sum(v for _,v,_ in T)/max(1,stop-a)/1e3),[(k,round(v/max(1,stop-a)/1e3)) for k,v in c.most_common(2)])
