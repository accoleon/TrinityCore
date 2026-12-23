import sys,json
sys.path.insert(0,'/tmp/qw/x/r'); import mj
S,k,a,who=sys.argv[1],sys.argv[2],float(sys.argv[3]),sys.argv[4]; n=float(sys.argv[5]) if len(sys.argv)>5 else 12
P=next(mj.load(f'/tmp/qw/{S}/p',[k])); mem=P['mem'];g=[x for x in mem if mem[x].startswith(who)][0]
exec(open('/tmp/qy/exits.py').read().split('tot=')[0].split('import mj')[1])
last=None;lp=0
for e in P['ev']:
    if e[1]!=g or not a-9<=e[0]<=a+n: continue
    x=e[4]; o=''
    if e[2]=='shelter' and e[3]!='phase': o={q:x.get(q) for q in('via','why','index','path_yd','eta_ms','spot_x','spot_y','standing','hazards','result','nearest_centre_yd') if q in x}
    elif e[2]=='damage' and e[3]=='taken' and x.get('spell')==1252825: o='TICK %d'%x['damage']
    elif e[2]=='damage' and e[3]=='taken' and x.get('spell') in(1253043,1252826): o='RING %d %d'%(x['spell'],x['damage'])
    elif e[2]in('avoid','steer','owner') or (e[2],e[3]) in(('spacing','posture'),('spacing','step_aside'),('target','reach'),('encounter','walk')): o={q:v for q,v in x.items() if q in('what','source','spell_id','caller','dst_x','dst_y','spot_x','spot_y','x','y','why','result','target','owner','end','walk_yd','radius','distance','kind','site','tries')}
    elif e[2] in('death','cc'): o=x
    elif e[2]=='rotation' and e[3]=='interrupt': o=x.get('what')
    if e[5] is not None and (not o) and e[0]-lp>.45: o='.'
    if o:
        lp=e[0]; i=inside(e[5],e[6]) if e[5] is not None else '?'
        print(f"{e[0]-a:+.2f}",'IN ' if i else 'out',(round(e[5],1),round(e[6],1)) if e[5] is not None else '',e[2]+'.'+e[3] if o!='.' else '',str(o)[:330] if o!='.' else (x.get('target','') if e[3]=='done' else ''))
