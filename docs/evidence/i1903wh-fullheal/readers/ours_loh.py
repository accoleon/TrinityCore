"""ours_loh.py NAME=FILE.sqlite...: Lay on Hands of our healers from the heals that landed (heal_done 633), not from the orders: uses a key, on whom, at what health; every stretch of a
living member below 25 percent for 1 s or more: whether it stood ready (recovery: the shortest gap seen), the member barred by Forbearance (a use of 633 or 1022 on it, or 642 by itself, within 30 s),
in reach, what was done; every death with the same. Purgatory's killing blows are left out."""
import sqlite3,sys,json,collections as C,statistics as S,bisect
SP={65:'Holy',250:'Blood',261:'Subtlety',262:'Elemental',71:'Arms'}
def load(f):
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); K=[]
    for q,i,z,e in c.execute('select id,instance_id,started_ms,ended_ms from keystone_run').fetchall():
        M={g:(n,r,SP.get(s,s)) for g,n,r,s in c.execute('select guid,name,role,spec from keystone_member where keystone_run=?',(q,))}
        h=[g for g in M if M[g][1]=='healer'][0]; e=e or c.execute('select max(t) from member_sample where instance_id=?',(i,)).fetchone()[0]
        hp={g:[(t,100*a/m,x/100,y/100) for t,a,m,x,y in c.execute('select t,hp,max_hp,x,y from member_sample where guid=? and t between ? and ? and max_hp>0 order by t',(g,z-5000,e))] for g in M}
        loh=[]
        for t,g,thp,tm,ef in c.execute('select h.t,u.low,h.target_hp,h.target_max_hp,h.effective from heal_done h join unit u on u.id=h.target where h.guid=? and h.spell in(633,471195) and h.t between ? and ? order by h.t',(h,z,e)):
            if loh and t-loh[-1][0]<1500: loh[-1][3]+=ef or 0; continue
            loh.append([t,g,tm,ef or 0])
        forb=[(t,g) for t,g,_,_ in loh]
        for t,g,p in c.execute("select t,guid,payload from event_row where guid=? and type in('external_cast','cast_verified','cast') and (payload like '%\"spell\":1022%' or payload like '%\"spell\":642%')",(h,)):
            j=json.loads(p); forb.append((t,j.get('target_guid') if j['spell']==1022 else h))
        for t, in c.execute('select t from member_aura where guid=? and spell=642 and what=0',(h,)): forb.append((t,h))
        dead=[]
        for t,g,sp,m,hr in c.execute('select t,guid,spell,max_hp,health_removed+absorbed from damage_taken where killed=1 and instance_id=? and t between ? and ?',(i,z,e)):
            a=[x[1] for x in hp.get(g,[]) if t+100<=x[0]<=t+1100]
            if a and min(a)>0: continue
            dead.append((t,g,sp,100*hr/m))
        K.append(dict(i=i,z=z,e=e,M=M,h=h,hp=hp,loh=loh,forb=forb,dead=dead,name=M[h][0]))
    return c,K
def at(v,t):
    j=bisect.bisect_right(v,(t,1e9))-1; return v[max(j,0)]
if __name__=='__main__':
    for a in sys.argv[1:]:
        n,f=a.split('='); c,K=load(f); rec=min([b[0]-a[0] for k in K for a,b in zip(k['loh'],k['loh'][1:])]+[600000])
        tot=sum(len(k['loh']) for k in K); hrs=sum(k['e']-k['z'] for k in K)/1000
        print(f"## {n}: keys {len(K)}, {tot} uses, {tot/len(K):.2f} a key, {1700*tot/hrs:.2f} in 1700 s; shortest gap {rec/1000:.0f} s"); on=C.Counter(); hps=[]; R=[]
        for k in K:
            for t,g,m,ef in k['loh']:
                v=k['hp'][g]; b=at(v,t-1); lo=min(x[1] for x in v if t-1500<=x[0]<=t) if any(t-1500<=x[0]<=t for x in v) else b[1]; r=c.execute("select json_extract(payload,'$.hp_pct') from event_row where guid=? and type='full_heal' and t between ? and ?",(k['h'],t-300,t+300)).fetchone(); h=r[0] if r else 100-100*ef/m
                on['tank' if k['M'][g][1]=='tank' else 'self' if g==k['h'] else 'other']+=1; hps.append(h)
                R.append((k['name'],(t-k['z'])/1000,k['M'][g][2],h,'full_heal' if r else 'rotation',min([x[1] for x in v if t+200<x[0]<=t+8000] or [-1])))
        print('   on',dict(on),'health quartiles',[round(x) for x in S.quantiles(hps,n=4)],'at 25 or less %d, 25-35 %d, 35-50 %d, over 50 %d'%(sum(h<=25 for h in hps),sum(25<h<=35 for h in hps),sum(35<h<=50 for h in hps),sum(h>50 for h in hps)),'by',dict(C.Counter(x[4] for x in R)),'lowest in the 8 s after <25: %d'%sum(0<=x[5]<25 for x in R))
        T=C.Counter(); L=[]
        for k in K:
            for g in k['M']:
                v=k['hp'][g]; s=None
                for x in v+[(1e15,100,0,0)]:
                    if 0<x[1]<25:
                        if s is None: s=x[0]
                        l=x[0]; continue
                    if s is None: continue
                    end=x[0] if x[0]<1e15 else l; dur=end-s; died=[d for d in k['dead'] if d[1]==g and s-100<=d[0]<=end+600]
                    if dur>=1000:
                        ready=not any(t<=s and s-t<rec for t,*_ in k['loh']); bar=any(w==g and 0<=s-t<30000 for t,w in k['forb']); hv=at(k['hp'][k['h']],s); p=at(v,s); d=((hv[2]-p[2])**2+(hv[3]-p[3])**2)**.5
                        used=any(s<=t<=end+300 and w==g for t,w,*_ in k['loh']); st='healer dead' if hv[1]<=0 else 'used' if used else 'on recovery' if not ready else 'Forbearance' if bar else 'out of reach' if d>40 else 'READY unused'
                        T[st]+=1; T[st+', died']+=bool(died)
                        if st=='READY unused': L.append(f"   {k['name']} {(s-k['z'])/1000:.1f} s {k['M'][g][2]} {'tank ' if k['M'][g][1]=='tank' else ''}{dur/1000:.1f} s below 25, lowest {min(y[1] for y in v if s<=y[0]<=end):.0f}, {d:.0f} yd{' DIED' if died else ''}")
                    s=None
        print('   stretches below 25 % of 1 s or more:',dict(T)); print(*L,sep='\n')
        for k in K:
            for t,g,sp,h in k['dead']:
                hv=at(k['hp'][k['h']],t-600); p=at(k['hp'][g],t-600); last=[(t-x)/1000 for x,*_ in k['loh'] if x<=t]; fb=[(t-x)/1000 for x,w in k['forb'] if w==g and 0<=t-x<30000]
                print(f"   death {k['name']} {(t-k['z'])/1000:.0f} s {k['M'][g][2]} by {sp} ({h:.0f} %), {((hv[2]-p[2])**2+(hv[3]-p[3])**2)**.5:.0f} yd, healer {hv[1]:.0f} %, Lay on Hands {'last %.0f s before'%last[-1] if last else 'never used'}, Forbearance {'%.0f s old'%min(fb) if fb else 'none'}")
        for x in R: print('   use %s %.0f s %s %.0f%% %s, lowest after %.0f'%x)
