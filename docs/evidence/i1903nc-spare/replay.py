"""The spare-seconds rule over the recorded decisions of +20 keys. Inputs in /tmp/nc: keys.json, gathers.json (load.py, cal2.py), SETS' archives, routes.txt, spawns.tsv, inc.tsv."""
import json,ctypes as C,subprocess,sqlite3,math,re,sys,collections,statistics as st
D=C.c_double; T='/home/accoleon/wowmidnight/stacks/active/i1903nc/tree'; O='/tmp/nc'
open(O+'/Define.h','w').write('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n')
subprocess.run(['g++','-std=c++20','-O2','-shared','-fPIC','-I'+O,f'-I{T}/src/server/game/Bots',f'{T}/docs/evidence/i1903nc-spare/replay.cpp','-o',O+'/replay.so'],check=True)
L=C.CDLL(O+'/replay.so'); L.seen.restype=L.share.restype=D; L.seen.argtypes=[D,C.c_int]; L.share.argtypes=[D]*3; L.waits.argtypes=[D]*5
A=lambda v:(D*len(v))(*v)
L.way.argtypes=[C.c_int,C.c_void_p,D]; L.spare.argtypes=[D,D,C.c_int,C.c_int,C.c_void_p]
L.plan.argtypes=[C.c_int,C.c_void_p,C.c_int,C.c_void_p,C.c_void_p,C.c_int,C.c_void_p,C.c_void_p,C.c_int,D,D,D,C.c_void_p]; L.joined.argtypes=[C.c_int,C.c_void_p,C.c_int,C.c_void_p,C.c_void_p,C.c_int,C.c_int,D,C.c_void_p]
ROUTE=collections.defaultdict(dict)
for l in open(O+'/routes.txt'):
    r,n,s=l.split(); ROUTE[r][int(n)]=[int(x) for x in s.split(',')]
SP={int(a):(int(b),float(x),float(y)) for a,b,x,y in (l.split('\t') for l in open(O+'/spawns.tsv').read().split('\n')[1:] if l)}
INC={int(a):tuple(map(float,v)) for a,*v in (l.split('\t') for l in open(O+'/inc.tsv').read().split('\n')[1:] if l)}
WAY=collections.defaultdict(list); PACE={}
for r,t,f,b,p in re.findall(r'^\(2825, (\d+), (\d+), (\d+), (\d+), ([\d.]+)\)',open(T+'/sql/updates/characters/bots/bots_2_data_bot_dungeon_pace.sql').read(),re.M): WAY[int(r)]+=[float(t),float(f),float(b)]; PACE[int(r)]=float(p)
RID=dict(zip(['blood','wide','log-26019547','log-26582959','log-26976463','log-27177711','log-27217303','log-27263458'],range(1,9)))
K=json.load(open(O+'/keys.json')); G=json.load(open(O+'/gathers.json')); MULT=1.1**-4
con={}; hp={}; pool={}
for s in {k['set'] for k in K}:
    con[s]=sqlite3.connect(f'{O}/{s}.sqlite')
    for e,i,h in con[s].execute("select u.entry,c.instance_id,max(c.max_hp) from creature_combat c join unit u on u.id=c.unit where c.max_hp>0 group by 1,2"): hp[s,i,e]=h
def health(s,i,e): return hp.get((s,i,e)) or st.median([v for (a,b,c),v in hp.items() if c==e] or [2e7])
def pools(k):
    q=(k['set'],k['inst'])
    if q not in pool: pool[q]=dict(con[k['set']].execute("select s.guid,max(s.max_hp) from member_sample s join keystone_member m on m.guid=s.guid join keystone_run r on r.id=m.keystone_run where r.instance_id=? and s.t between ? and ? group by 1",(k['inst'],k['start'],k['start']+300000)).fetchall())
    return pool[q]
LINK=10.
def creature(s,i,e,pack,h=None):
    t,o,sp,sc=INC.get(e,(0,0,0,1)); H=health(s,i,e); return [h or H,e,t*MULT,o*MULT,sp*MULT,pack,sc,H]
def model(k,d):
    M=pools(k); tank=set(k['tank']); b=[]
    for g,h in M.items():
        T_=g in tank; b+=[1.,h,d['tank_reach'],d['tank_heal_taken'],d['tank_heal_dealt'],d['tank_heal_health'],d['tank_spread'],d['tank_raw']] if T_ else [0.,h,d['other_reach']/max(1,len(M)-1),0,0,0,d['other_spread'],1.]
    return len(M),A(b),A([d['d1'],d['aoe_exp'],max(d['proj_draw_s'],4.),.5,d['burst_ready'],d['party_heal'],MULT,d['tank_reach_slope']])
def dist(a,b): return math.dist(SP[a][1:],SP[b][1:])
def evaluate(k,r,delay,forced=0.):
    """one gather: (row dict)"""
    d=next(x for t,x in k['decide'] if t==r['t']); m,B,F=model(k,d); s,i=k['set'],k['inst']; rid=RID[k['route']]; L.way(len(WAY[rid])//3,A(WAY[rid]),PACE[rid])
    order=[]; 
    for p in dict.fromkeys(int(x.split('.')[0]) for x in r['pulls'].split(',')):
        g=[x for x in ROUTE[k['route']].get(p,[]) if x in SP]
        if g: order.append(g)
    now=r['t']; forces=min(729,max([n for t,n in k['forces'] if t<=now] or [0])); bosses=sum(b<=now for a,b,e in k['kills']); died=sum(t<=now for t,g in k['died'])
    o=(D*4)(); L.spare(now+15*died+delay,now+delay,forces,bosses,o); sp,pace,left,ls=o
    row=dict(key=r['key'],route=k['route'],t=now,pulls=r['pulls'],n=r['n'],beside=r['beside'],logged=r['c'],died=r['died'],spare=sp,pace=pace)
    ts=[v for p,g in enumerate(order) for x in g for v in creature(s,i,SP[x][0],p)]; walk=[0.]+[max(0,min(dist(a,b) for a in order[j-1][:1] for b in order[j][:1])-30)/8 for j in range(1,len(order))]
    if not order: return None
    if not r['beside']:
        cut=(C.c_int*(len(order)+1))(*[int(0<j<len(order) and all(dist(a,b)>LINK for g in order[:j] for a in g for h in order[j:] for b in h)) for j in range(len(order)+1)])
        z=(D*26)(); go=lambda a,q:(L.plan(len(ts)//8,A(ts),m,B,F,len(order),A(walk),cut,int(d['lust']),a,q,left,z),list(z))[1]
        w=go(1.,0.); an=-math.log(max(1e-3,1-r['c']))/max(1e-6,w[0]/L.seen(1.,0)); w=go(an,0.); v=go(an,sp); q=L.share(sp,w[0]-v[2],left); ends=[int(x) for x in v[6:6+int(v[5])]]; sizes=[sum(map(len,order[a:b])) for a,b in zip([0]+ends,ends)]
        row|=dict(kind='cut' if len(ends)>1 else 'no_spare' if sp<=0 else 'linked' if not any(cut) else 'whole',before=w[0],after=v[2],sec=w[1],extra=v[3],share=q,sizes=sizes,chance=1-math.exp(-w[0]/L.seen(1.,0)),worst=1-math.exp(-v[4]/L.seen(1.,0)))
        return row
    run=[]
    at=k['start']+now*1000
    for e,a,h,b,eh in con[s].execute("select u.entry,c.begin_ms,c.begin_hp,c.end_ms,c.end_hp from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and c.begin_ms<=? and c.end_ms>? and u.entry in (%s)"%','.join(map(str,INC)),(i,at,at)): run+=creature(s,i,e,0,max(1.,h-(h-(eh or 0))*(at-a)/max(1,b-a)))
    nrun=len(run)//8
    for j in range(5,len(ts),8): ts[j]+=1
    def join(upto):
        t2=[v for j in range(0,len(ts),8) if ts[j+5]<=upto for v in ts[j:j+8]]; z=(D*6)(); L.joined(len(run+t2)//8,A(run+t2),m,B,F,upto+1,1,3.,z); return list(z),len(t2)//8
    if not nrun: return None
    w,n=join(len(order)); one,n1=join(1); an=-math.log(max(1e-3,1-r['c']))/max(1e-6,w[0]); w,one=([v*an if j%2==0 else v for j,v in enumerate(z)] for z in (w,one)); e=L.seen(w[0],1); apart=L.seen(w[2],1)+L.seen(w[4],0); q=L.share(sp,e-apart,left); saved=w[3]+3+w[5]-w[1]
    row|=dict(sec=w[1],before=e,share=q,chance=1-math.exp(-w[0]),worst=1-math.exp(-max(w[2],w[4])),running=nrun)
    if L.waits(e,apart,saved+4,sp,left): row|=dict(kind='wait',after=min(e,apart),extra=saved+4,sizes=[n])
    elif s=='i1903ma' and nrun+n>22:
        # the head's pack joins; the others are pulls of their own
        rest=w[5]; row|=dict(kind='head',after=min(e,L.seen(one[0],1)+L.seen(max(0,w[4]-one[4]),0)),extra=max(0,one[1]+rest-w[1]) if len(order)>1 else 0,sizes=[n1,n-n1])
        if nrun+n1>22: row['kind']='head!'
    else: row|=dict(kind='join',after=e,extra=0.,sizes=[n])
    return row
if __name__=='__main__':
    out=[]
    for k in K:
        if k['set'] not in ('i1903ma','i1903lq7'): continue
        delay=0.; rows=[]
        for r in G:
            if r['key']!=[k['set'],k['inst']]: continue
            x=evaluate(k,r,delay)
            if x: rows.append(x); delay+=x['extra']
        last=k['forces'][-1]; rid=RID[k['route']]; L.way(len(WAY[rid])//3,A(WAY[rid]),PACE[rid]); o=(D*4)(); end=k['end']; pen=15*len(k['died'])
        if not k['result']:
            t,f=k['forces'][-1]; b=sum(y<=t for a,y,e in k['kills']); L.spare(t+pen,t,min(729,f),b,o); end=t+o[3]*o[1]
        out.append(dict(key=k['set']+' '+str(k['inst']),route=k['route'],result=k['result'] or 'unfinished',died=len(k['died']),before=sum(x['before'] for x in rows),after=sum(x['after'] for x in rows),extra=delay,finish=end+pen,rows=rows))
    json.dump(out,open(O+'/replay.json','w'))
    allr=[x for k in out for x in k['rows']]
    f=[x for x in allr if not x['beside']]; print('replayed against logged chance, fresh: median difference',round(st.median(x['chance']-x['logged'] for x in f),3),'mean |diff|',round(st.mean(abs(x['chance']-x['logged']) for x in f),3)); f=[x for x in allr if x['beside']]; print('beside',round(st.median(x['chance']-x['logged'] for x in f),3),round(st.mean(abs(x['chance']-x['logged']) for x in f),3))
    print('\n| key | route | result | deaths seen | expected before | after | seconds added | finish before | after (limit 1920) |\n|---|---|---|---|---|---|---|---|---|')
    for k in out: print(f"| {k['key']} | {k['route']} | {k['result']} | {k['died']} | {k['before']:.2f} | {k['after']:.2f} | {k['extra']:.0f} | {k['finish']:.0f} | {k['finish']+k['extra']:.0f} |")
    print(collections.Counter((k['key'].split()[0],x['kind']) for k in out for x in k['rows']))
    with open(T+'/docs/evidence/i1903nc-spare/gathers.md','w') as fh:
        fh.write('| key | route | t | route pulls | creatures | beside | logged chance | replayed | spare s | share s | what | creatures after | worst chance after | projected s | added s | deaths seen |\n|'+'---|'*16+'\n')
        for x in allr: fh.write(f"| {x['key'][0]} {x['key'][1]} | {x['route']} | {x['t']:.0f} | {x['pulls']} | {x['n']} | {x['beside']} | {x['logged']:.2f} | {x['chance']:.2f} | {x['spare']:.0f} | {x['share']:.0f} | {x['kind']} | {'+'.join(map(str,x['sizes']))} | {x['worst']:.2f} | {x['sec']:.0f} | {x['extra']:.0f} | {x['died']} |\n")
