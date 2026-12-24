import sqlite3,sys,json,math
P8={11000505,11000525,11000529,11000530,11000535}; P67={11000620,11000622,11000625,11000608,11000611,11000613,11000618,11000619}
END=float(sys.argv[2]) if len(sys.argv)>2 and sys.argv[2].isdigit() else 420
def main(f):
    db=sqlite3.connect(f); nm=dict(db.execute("select guid,name from bot")); out=[]
    for inst,s in db.execute("select instance_id,started_ms from keystone_run order by 1").fetchall():
        mem=dict(db.execute("select m.guid,m.role from keystone_member m join keystone_run k on k.id=m.keystone_run where k.instance_id=?",(inst,)))
        tank=[g for g,r in mem.items() if r=='tank'][0]
        T=lambda t:(t-s)/1000
        ev=[(T(t),g,ft,ty,json.loads(p)) for t,g,ft,ty,p in db.execute("select t,guid,feature,type,payload from event_row where instance_id=? and t between ? and ? and subsystem='Group' and feature in('pull','route','gate') and type not in('stand_pack','stand_reason') order by t",(inst,s,s+END*1000))]
        r={'key':inst}
        for sp in (11000565,11000593):
            e=[x for x in ev if x[3] in('engaged','add') and x[4].get('spawn_id')==sp]
            if e:
                t0=e[0][0]; X,Y=e[0][4]['x'],e[0][4]['y']; near=[]
                for g in mem:
                    q=db.execute("select x,y from member_sample where guid=? and t<=? order by t desc limit 1",(g,s+t0*1000)).fetchone()
                    if q: near.append((math.dist((q[0]/100,q[1]/100),(X,Y)),mem[g] if mem[g]!='dps' else nm[g][:5]))
                near.sort(); last=[x for x in ev if x[1]==tank and x[0]<=t0 and x[2]=='pull' and x[3]=='chain' and x[4]['result'] in('regroup','target','draw','collapsed','gathered','stand','stand_short')]
                k=db.execute("select min(t) from event_row where instance_id=? and feature='pull' and type='kill' and t>? and payload like ?",(inst,s+t0*1000,'%%"spawn_id":%d%%'%sp)).fetchone()[0]
                r['j%d'%(sp%1000)]='%.0fs %s %.0fyd after:%s killed %s'%(t0,near[0][1],near[0][0],last[-1][4]['result']+'@%.0f'%last[-1][0] if last else '-','%.0f'%T(k) if k else '-')
        w=0;st={}
        det=[]
        for t,g,ft,ty,d in ev:
            if ty=='patrol_pass' and d.get('walk')!='run_back':
                k=d['walk']
                if d['result']=='holds': st[k]=t
                elif k in st: w+=t-st[k]; det.append('%s%.0f@%.0f'%(k,t-st[k],st[k])); del st[k]
        # A hold without an end row ends when the tank leaves the place it held at.
        for k,t in st.items():
            q=db.execute("select t,x/100.0,y/100.0 from member_sample where guid=? and t>=? and t<=? order by t",(tank,s+t*1000-1500,s+END*1000)).fetchall()
            left=next((T(a) for a,x,y in q if T(a)>t and math.dist((x,y),q[0][1:])>5),t) if q else t
            w+=left-t; det.append('%s%.0f@%.0f*'%(k,left-t,t))
        r['wait']=('%.0f '%w)+','.join(det)
        eng={x[4]['spawn_id']:x[0] for x in reversed(ev) if x[3]=='engaged' and x[4].get('spawn_id')}
        kill={x[4]['spawn_id']:x[0] for x in ev if x[3]=='kill' and x[4].get('spawn_id')}
        d8=min((eng[i] for i in P8 if i in eng),default=None)
        r['drawn8']=d8 and round(d8)
        st8=[x for x in ev if d8 and x[0]>=d8 and x[1]==tank and x[3]=='chain' and x[4]['result'] in('stand','stand_short')]
        r['stand8']=st8 and round(st8[0][0]) or None
        g2=max((kill[i] for i in P67 if i in kill and (d8 is None or kill[i]<d8+60)),default=None)
        r['end2']=g2 and round(g2)
        h=db.execute("select min(d.t) from damage_done d join unit u on u.id=d.target where u.entry=241812 and d.instance_id=? and d.amount>0",(inst,)).fetchone()[0]
        h=h and T(h)
        if h and h<END:
            r['hoard']=round(h); r['g3']=round(h-g2) if g2 else None; r['alive8']=sum(1 for i in P8 if i in eng and kill.get(i,1e9)>h and eng[i]<h)
        else: r['hoard']=None;r['g3']='>%d'%(END-g2) if g2 else None;r['alive8']=None
        k8=max((kill[i] for i in P8 if i in kill),default=None); r['dead8']=k8 and len([i for i in P8 if i in kill])==5 and round(k8) or None
        de=[(T(t),g) for t,g in db.execute("select t,guid from damage_taken where instance_id=? and killed=1 and t between ? and ? order by t",(inst,s,s+END*1000)) if g in mem]
        r['deaths']='%d %s'%(len(de),','.join('%.0f%s'%(t,'T' if g==tank else '') for t,g in de))
        r['wipes']=len(set(round(T(t)) for (t,) in db.execute("select t from event_row where instance_id=? and t between ? and ? and feature='wipe' and type='wipe'",(inst,s,s+END*1000))))
        out.append(r)
    return out
if __name__=='__main__':
    for r in main(sys.argv[1]): print(' | '.join('%s=%s'%(k,v) for k,v in r.items()))
