"""stalls.py LOG... : BOTPERF_STALL rows of a Server.log by thread and cause, and every synchronous database row in them. --from/--to end_ms bounds."""
import sys,re,collections
a=sys.argv[1:]; lo,hi=0,1<<60
if '--from' in a: i=a.index('--from'); lo=int(a[i+1]); del a[i:i+2]
if '--to' in a: i=a.index('--to'); hi=int(a[i+1]); del a[i:i+2]
C=collections.defaultdict(list); db=[]
for f in a:
    for l in open(f,errors='replace'):
        if 'BOTPERF_STALL' not in l: continue
        kind=l.split('BOTPERF_STALL ')[1].split()[0]; kv=dict(re.findall(r'(\w+)=(\S+)',l)); e=int(kv.get('end_ms',0))
        if not lo<=e<=hi: continue
        w=int(kv['wall_ms']); q=int(kv.get('queued_ms',0)); L=dict((k,int(v)) for k,v in re.findall(r'(\w+):(\d+)',kv.get('longest','')))
        s={k:v for k,v in L.items() if k.startswith('sync_db') or k in('route_load',)}
        if s: db.append((e,kind,kv.get('map','-'),w,s))
        if s and max(s.values())*2>w: c='database wait ('+max(s,key=s.get)+')'
        elif q*2>w: c='waits for a processor (queued more than half)'
        elif 'bot_login_enter' in L and L['bot_login_enter']*2>w: c='login of a bot'
        elif 'world_maps' in L and L['world_maps']*2>w: c='waits for the slowest map'
        else: c='work: '+(max(L,key=L.get) if L else 'not named')
        C[kind,c].append(w)
print('| thread | cause | stalls | longest ms |\n|---|---|--:|--:|')
for (k,c),v in sorted(C.items(),key=lambda x:(x[0][0],-len(x[1]))): print(f'| {k} | {c} | {len(v)} | {max(v)} |')
print('\nrows with a synchronous database call or a route load:'); [print(*r) for r in db]
