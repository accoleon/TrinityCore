from reach import *
for k,(label,run,inst,start,end) in KEYS.items():
    last=c.execute("select max(t) from member_sample where instance_id=? and run_id=?",(inst,run)).fetchone()[0]; end=KEYS[k][4]=min(end,last)
    _,sp,secs=spans_of(k)
    ch=collections.Counter(p['result'] for _,_,p in rows(k,'pull','chain') if p.get('result') in('healer_wait','closes_up'))
    held=sum(1 for _,_,p in rows(k,'pull','chain') if p.get('result')=='healer_wait' and p.get('healer_held'))
    d=[f"{MEMBERS[g][1][:3]}@{sec(k,t):.0f}" for t,g,_ in rows(k,'death','died')]
    print(label,f"{sec(k,last):.0f} s: out of reach {sum(secs.values())} | waits {dict(ch)} held {held} | deaths {d} | "+", ".join(f"{sec(k,b):.0f} {SPEC[MEMBERS[g][2]][:3]} {(e-b)//1000+1}" for g,b,e,f,u,dd,hp in sp if e-b>=4000))
