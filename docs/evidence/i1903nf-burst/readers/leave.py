exec(open("/tmp/nf/tl.py").read().split('if __name__')[0])
for db,ks in (("nd.sqlite","aa af ak ab ag al ac ah am ad ai an"),("nf.sqlite","aa ae ai ab af aj ac ag ak ad ah al")):
    O=m.Ours("/tmp/nf/"+db)
    for k in ks.split():
        P=O.parties(20,{k})[0]; ch=P.chains(); c=m.our_gather_chains(P,8)[0]; s=ch[c]["stand"] or 0
        print(db,k,"stand clock",round((s-P.start)/1000) if s else None,"next gathers begin after stand:",[(x,round((e["begin"]-s)/1000)) for x,e in ch.items() if e.get("begin") and s and 0<e["begin"]-s<60000])
