"""pace.py: what a speed ability on the idle walks saves in the recorded keys: every walk of 8 s and more of cause.py's list. Death's Advance (35 %, 10 s, back after 45 s) when its last cast is that long ago and nobody spent it in the span, Wind Rush Totem (40 % for the 7 s in and after its ring, 120 s) on walks of 60 yd and more past the first 10 s.
A later cast is not taken back when an earlier one is added; `delays` counts the recorded casts within 45 s after an added one."""
import re,sqlite3,json,sys,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=c.execute('select max(run_id) from run').fetchone()[0]; nm={n:g for g,n in c.execute('select guid,name from bot')}; st={}
for t,p in c.execute("select t,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    p=json.loads(p)
    if p.get('result')=='running': st.setdefault(p['group'][-1],t)
suf={1:'aa',2:'ab',3:'ac',4:'ad',5:'ba',6:'bb',7:'bc',8:'bd'}; DA=C.Counter(); WR=C.Counter(); n=C.Counter(); L=C.Counter(); delays=0
for l in open(sys.argv[2]):
    m=re.match(r'\+\d+ (\d) (\d+)\+(\d+) \| (.*)',l)
    if not m: continue
    w=sum(int(x) for x in re.findall(r'walk \w+ the pick (\d+)',m[4]))
    if w<8: continue
    k=int(m[1]); s=int(m[2]); e=s+int(m[3]); T=st[m[1]]
    q=lambda name,sp,ty:[(t-T)/1000 for t, in c.execute(f"select t from event where run_id=? and guid=? and type=? and json_extract(payload,'$.spell')=?",(R,nm[name+suf[k]],ty,sp))]
    d=q('Kedrel',48265,'move_ability'); r=q('Gouglor',192077,'gather_speed'); n[k]+=1
    a=e-w; mem={g:x for x,g in nm.items() if x.endswith(suf[k])}; pos={}
    for t,g,x,y in c.execute(f"select t,guid,x,y from event where run_id=? and t between ? and ? and guid in({','.join(map(str,mem))}) and x is not null order by t",(R,T+(a-1)*1000,T+(a+2)*1000)): pos[mem[g][:4]]=(x,y)
    lag='Kedr' in pos and max(((pos['Kedr'][0]-x)**2+(pos['Kedr'][1]-y)**2)**.5 for x,y in pos.values())>30; L[k]+=lag
    if not lag and not any(s<=x<=e for x in d) and s-max([x for x in d if x<s] or [-99])>=45:
        DA[k]+=min(w*(1-1/1.35),3.5); delays+=any(e<x<s+45 for x in d)
    if w>=18 and s-max([x for x in r if x<e] or [-999])>=120: WR[k]+=min((w-10)*(1-1/1.4),2.8)
print('key | walks of 8 s+ | of them a member over 30 yd from the tank as the walk begins (the tank spends nothing) | seconds saved by Death\'s Advance | by Wind Rush Totem')
for k in sorted(n): print(k,'|',n[k],'|',L[k],'| %.0f | %.0f'%(DA[k],WR[k]))
print('sum |',sum(n.values()),'|',sum(L.values()),'| %.0f | %.0f ; recorded casts within 45 s after an added one: %d'%(sum(DA.values()),sum(WR.values()),delays))
