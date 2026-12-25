exec(open("/tmp/nf/tl.py").read().split('if __name__')[0])
def f(T):
    c=[x for x in T["C"] if x[1]==280719 and x[0]>-15]
    if not c: return "no Secret Technique"
    t=c[0][0]; ids={282449,280720,1269560}
    n=len({d[4] for d in T["D"] if d[1] in ids and t-.1<=d[0]<=t+1.5})
    b=[x[0] for x in T["C"] if x[1]==121471 and x[0]>-15]
    return f"Blades {b[0]:+.1f} s, Secret Technique {t:+.1f} s on {n}" if b else f"Secret Technique {t:+.1f} on {n}"
for r,a,b in (("24953478","aa af ak","aa ae ai"),("23351536","ab ag al","ab af aj"),("24460440","ac ah am","ac ag ak"),("23320902","ad ai an","ad ah al")):
    print(r,"log:",f(ref_tl(r)))
    for db,ks in (("nd.sqlite",a),("nf.sqlite",b)):
        for k in ks.split(): print("  ","i1903"+db[:2],k,f(ours_tl("/tmp/nf/"+db,k)))
