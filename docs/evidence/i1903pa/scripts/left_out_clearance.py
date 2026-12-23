import math,csv,re
exec(open("/tmp/wpa_clear.py").read().split("g=open")[0])
g=open("/home/accoleon/wowmidnight/stacks/active/i1903pa/tree/docs/evidence/i1903pa/guides/den-of-nalorakk.guide").read()
R={int(m[1]):m[2].split(",") for m in re.finditer(r"^route keystone/wide (\d+) spawn ([\d,]+)",g,re.M)}
BL={s for m in re.finditer(r"^route keystone/blood (\d+) spawn ([\d,]+)",g,re.M) for s in m[2].split(",")}
on={s for v in R.values() for s in v}
out={"8":None}
def path(s): 
    r=SP[s]; return PT.get(r["p"]) or PT.get(s) or [(float(r["x"]),float(r["y"]))]
H={"241869","241814","241872","241874","241876","245146","241816","245752","245190","245143","245855","245139","241911","241808","250478","241813","245145"}
print("left out creature | patrols | nearest routed spawn yd | that pull | in route blood")
for s,r in SP.items():
    if r["id"] in H and s not in on:
        w=path(s); segs=list(zip(w,w[1:])) or [(w[0],w[0])]
        d,k=min((min(segd((float(SP[q]["x"]),float(SP[q]["y"])),a,b) for a,b in segs),k) for k,v in R.items() for q in v if abs(float(SP[q]["z"])-float(r["z"]))<25)
        if d<30: print(r["id"],s,"|",len(w)>1,"| %.1f | pull %d | %s"%(d,k,s in BL))
