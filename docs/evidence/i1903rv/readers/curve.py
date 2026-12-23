"""curve.py: party damage a second (net of absorbs) per second of trash fight by creatures alive, beside the fitted curve of the party's own last learn row."""
import lib,json,sqlite3,collections as C,bisect,statistics as st,pickle
S=lib.load('S.pkl')
def fits(tag,s):
    db=sqlite3.connect(f'file:{tag}.sqlite?immutable=1',uri=True); st0=s.s['start']; out=[]; dec=[]; seed=None
    for t,p in db.execute("select t,payload from event where run_id=2 and subsystem||feature like '%pull' and type='capacity' and t between ? and ? order by t",(st0-60000,st0+3800000)):
        p=json.loads(p)
        if p.get('instance_id')!=s.s['inst']: continue
        x=(t-st0)/1000
        if p['result']=='decide': dec.append((x,p)); seed=p['d1']/p['damage_mult']
        if p['result']=='learn': out.append((x,p['damage_mult'],p['aoe_exp'],p.get('curve')))
    return out,dec,(st.median(p['d1']/p['damage_mult'] for _,p in dec) if dec else None)
if __name__=='__main__':
    F={k:fits(k[:2],S[k]) for k in S if k[:2] in('rg','qz')}; pickle.dump(F,open('fits.pkl','wb'))
    tot={k:C.Counter() for k in S}
    for k,s in S.items():
        for x in s.s['d']: tot[k][x[5]]+=x[3]
    for tag,ks in(('log24',['26968381']),('log21',['22980036']),('rg20',[k for k in S if k[:3]=='rga']),('rg24',[k for k in S if k[:3]=='rgb']),('qz24',[k for k in S if k[:3]=='qzb'])):
        sec=C.Counter(); dm=C.Counter(); mem=C.defaultdict(C.Counter); pr=C.Counter()
        for k in ks:
            s=S[k]; f=F.get(k)
            for i in s.trash:
                n=len([g for g in s.alive.get(i,()) if tot[k][g]>1e6]); n=min(n,16)
                if not n: continue
                sec[n]+=1
                for q in lib.SPECS: mem[n][q]+=s.dmg[q].get(i,0)
                if f:
                    m=[x for x in f[0] if x[0]<=i]; a,b=(m[-1][1:3] if m else (2.,.45)); pr[n]+=a*f[2]*n**b
        print(tag,'keys',len(ks))
        for n in sorted(sec):
            t=sum(mem[n].values())/sec[n]/1e6
            print(f"  {n:2} alive {sec[n]/len(ks):5.0f} s  party {t:5.2f} M/s"+(f"  curve {pr[n]/sec[n]/1e6:5.2f}  ratio {t/(pr[n]/sec[n]/1e6):.2f}" if pr else '')+'  '+' '.join(f"{q[:4]} {mem[n][q]/sec[n]/1e3:4.0f}" for q in lib.SPECS))
    for k in F: print(k,'d1 seed %.0fk'%(F[k][2]/1e3),'last fit',F[k][0][-1][1:])
