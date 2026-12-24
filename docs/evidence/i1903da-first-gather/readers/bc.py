import sys
from lib import *
q=db(sys.argv[1])
def who(s,lab,hi):
    ev=sorted([(t,0,ty) for t,w,ab,ty,_,_ in s.auras if w=="Brewmaster" and ab==228563]); ca=sorted((t,s.name(ab)) for t,w,ab,_,own in s.casts if w=="Brewmaster" and own)
    c=collections.Counter()
    for t,_,ty in ev:
        if ty=="removebuff":
            n=[(abs(t-a),n) for a,n in ca if -0.15<=a-t<=0.75 and n in("Tiger Palm","Keg Smash","Purifying Brew","Breath of Fire","Celestial Infusion","Expel Harm","Black Ox Brew")] if lab=="ours" else [(abs(t-a),n) for a,n in ca if abs(a-t)<=.12]
            c[min(n)[1] if n else "?"]+=1
    print(lab,s.tag,dict(c.most_common(8)),"applied",sum(1 for e in ev if e[2]=="applybuff"))
    pb=[a for a,n in ca if n=="Purifying Brew"]; up=0; kept=0; iv=[]; st=None
    for t,_,ty in ev:
        if ty=="applybuff": st=t
        elif ty=="removebuff" and st is not None: iv.append((st,t)); st=None
    print("    PB pressed inside a combo window (not at its end):",sum(1 for p in pb for a,b in iv if a+.05<p<b-.15))
for r in ("26582959","26019547"): who(refside(r,1500),"log",1500)
for k in (2,5): who(ourside(k,sys.argv[1]),"ours",130)
