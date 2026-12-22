import lib,collections,json,math
N={}
W=[("ub",327.7,"Feral"),("uc",349.4,"Feral"),("ud",200.8,"Feral"),("uf",335.9,"Feral"),("uf",189.0,"Resto"),("ub",290.6,"Feral"),("tb",554.1,"Feral"),("td",61.0,"Feral"),("tf",30.2,"Resto"),("tc",658.8,"Outlaw"),("td",716.6,"Feral"),("te",398.4,"Feral"),("te",751.4,"Feral"),("ua",286.0,"Resto"),("ud",1026.5,"Arms"),("uf",719.0,"Feral")]
for s,t,r in W:
    P=lib.Party(s);g=P.gid[r];print(f"\n== {s} {t} {r}")
    n=0
    for a,gg,k,x,y,q in P.ev:
        if gg!=g or not t-2.2<a<t+.35: continue
        if k in('rotation/cast_verified','rotation/cast','rotation/engage','target/assist','cooldown/cast','heal/cast','rotation/cast_unverified','rotation/interrupt','encounter/move_ability','controller/order','pull/open_refused') or (k in('damage/done','damage/white') and n<14):
            if k.startswith('damage'): n+=1
            z={h:q[h] for h in('spell','spell_name','target','target_entry','kind','state','role','what','reason','read_ms','step','aoe','amount','x','y') if h in q and q[h] not in('',None)}
            if 'target_guid' in q: z['g']=str(q['target_guid'])[-6:]
            print('  ',round(a-t,2),k,(round(x),round(y)) if x else '',json.dumps(z)[:230])
