import sys,math; sys.argv=[sys.argv[0]]+sys.argv[1:]
A=sys.argv[1:]
exec(open("/tmp/nf/tl.py").read().split('if __name__')[0])
from collections import Counter
db="/tmp/nf/"+(A[0] if A else "nd.sqlite")
PAIR={"24953478":("aa","af","ak"),"23351536":("ab","ag","al"),"24460440":("ac","ah","am"),"23320902":("ad","ai","an")}
if A and A[0]=="nf.sqlite": PAIR={"24953478":("aa","ae","ai"),"23351536":("ab","af","aj"),"24460440":("ac","ag","ak"),"23320902":("ad","ah","al")}
if len(A)>1: PAIR={k:v for k,v in PAIR.items() if k in A[1].split(",")}
GR={"BP":(319175,{319175,319190,1269565}),"SecTec":(280719,{282449,280720,1269560}),"Storm":(197835,{197835,212743}),"Evis":(196819,{196819,328082,1269205}),}
PASS={459497:"NimbleF",279043:"BladesRep",386081:"Linger",1309309:"GoreEcho",1264397:"Lashe"}
def meas(T,lo,hi):
    D=[d for d in T["D"] if lo<=d[0]<hi]; C=[c for c in T["C"] if lo<=c[0]<hi]
    o={"dps":sum(d[2] for d in D)/(hi-lo)}
    for n,(cid,ids) in GR.items():
        cs=[c for c in C if c[1]==cid]; ds=[d for d in D if d[1] in ids]
        o[n]=(len(cs),len(ds)/max(1,len(cs)),sum(d[2] for d in ds)/max(1,len(ds)),sum(d[2] for d in ds)/(hi-lo))
    for k,n in PASS.items(): o[n]=sum(d[2] for d in D if d[1]==k)/(hi-lo)
    o["other"]=o["dps"]-sum(o[n][3] for n in GR)-sum(o[n] for n in PASS.values())
    ct=sorted(c[0] for c in C if c[1] in MAIN and c[1] not in (185313,121471))
    o["gcd"]=len(ct); o["idle"]=sum(max(0,b-a-1.05) for a,b in zip([lo]+ct,ct+[hi]))
    en=[c[3] for c in C if c[1] in MAIN and c[3] is not None]; o["en100"]=sum(e>=100 for e in en)/max(1,len(en))
    def up(ids):
        z=[(max(a,lo),min(b,hi)) for i in ids for a,b in T["A"].get(i,[]) if b>lo and a<hi]; s=0;e=lo
        for a,b in sorted(z): s+=max(0,b-max(a,e)); e=max(e,b)
        return s/(hi-lo)
    o["up"]={"Dance":up([185313,185422]),"Blades":up([121471]),"Pot":up([1236994]),"Trk":up([1297761]),"Lust":up([32182,80353,2825,390386,264667]),"Gore":up([1309274]),"FW":up([1264521]),"FF":up([441326])}
    sec=[len({d[4] for d in D if lo+i<=d[0]<lo+i+1}) for i in range(int(hi-lo))]
    o["tgt"]=sum(sec)/len(sec)
    return o
W=(-10,50) if len(A)<3 else tuple(map(float,A[2].split(",")))
def line(n,o):
    return f"{n:9s} dps {o['dps']/1e3:5.0f} | "+" ".join(f"{k} {o[k][0]:2d}x{o[k][1]:4.1f}x{o[k][2]/1e3:3.0f}k={o[k][3]/1e3:3.0f}" for k in GR)+" | "+" ".join(f"{v} {o[v]/1e3:3.0f}" for v in PASS.values())+f" oth {o['other']/1e3:3.0f} | gcd {o['gcd']} idle {o['idle']:4.1f} e100 {o['en100']:.2f} tgt {o['tgt']:4.1f} | "+" ".join(f"{k} {v:.2f}" for k,v in o["up"].items())
if __name__=="__main__":
    for r,ks in PAIR.items():
        T=ref_tl(r); print(line(r,meas(T,*W)))
        for k in ks:
            try: T=ours_tl(db,k)
            except Exception as e: print(k,repr(e)); continue
            print(line(k,meas(T,*W)),{x:T[x] for x in("wipe","dead","nostand")})
