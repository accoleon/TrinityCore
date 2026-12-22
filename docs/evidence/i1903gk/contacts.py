
import lib,collections,math
C=collections.Counter()
for s,T,names in [("tb",336.9,("0000D8",)),("tc",667.5,("0000C4",)),("td",243.5,("0000A2",)),("td",720.8,("0000C0",)),("te",398.6,("0000E0",)),("ua",300.5,("0000A9","0000AD")),("ub",38.7,("000047",)),("uc",637.1,("0000BC",)),("ue",348.7,("000098",))]:
    P=lib.Party(s); m=[k for k in P.mob if k[-6:]==names[0]][0]; t0=P.mob[m][0]
    print(f"\n== {s} death {T}; {P.mob[m][4]} first contact {t0:.1f}")
    for a,g,k,x,y,q in P.ev:
        if k=="pull/engaged" and q["guid"]==m: print("  engaged",round(a-t0,1),q["victim"],q.get("spawn_id"),P.role.get(g))
        if k=="damage/done" and q["target_guid"]==m and a<t0+1.2: print("   dmg",round(a-t0,2),P.role[g],q["spell"],q["amount"])
    for g,r in P.role.items():
        pos=[(a,x,y) for a,gg,k,x,y,q in P.ev if gg==g and x is not None and t0-9<a<t0+.3]
        print("  ",r,"path",[(round(a-t0,1),round(x),round(y)) for a,x,y in pos[::max(1,len(pos)//5)]][-6:])
        o=[(round(a-t0,1),q.get("owner") or q.get("what") or q.get("why") or q.get("by") or str(q)[:80]) for a,gg,k,x,y,q in P.ev if gg==g and k=="owner/claim" and t0-9<a<t0+.3]; print("      claims",o[-5:])
    o=[(round(a-t0,1),P.role.get(g),k,str({z:v for z,v in q.items() if z not in("group","instance_id","guid","x","y","z","in_pack") and v not in("",0,None)})[:330]) for a,g,k,x,y,q in P.ev if t0-12<a<t0+.5 and (k.startswith("pull/") and k not in("pull/engaged","pull/stand_pack","pull/kill","pull/capacity") or k.startswith(("gate/","boon/","lead/")))]
    for z in o[-9:]: print("    ",*z)
