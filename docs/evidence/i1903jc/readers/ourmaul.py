import sys,json; sys.path.insert(0,sys.argv[3])
from ours import load,role
first=1
for p in load(sys.argv[1],int(sys.argv[2]),"Nalorakk",("Combat.damage","Combat.death","Combat.cooldown","Combat.rotation","Combat.timeline")):
    print("==",p["tag"],p["result"],round(p["len"]))
    if p["tag"][0] not in "jk": continue
    for t,g,k,ty,x,y,d in p["ev"]:
        if k=="Combat.damage" and ty=="taken" and str(d.get("spell"))=="1242887" or k=="Combat.damage" and ty=="taken" and d.get("spell_id")==1242887:
            if first: print(json.dumps(d)); first=0
            own=[(round(u-t),e.get("spell_name")) for u,gg,kk,tt,_,_,e in p["ev"] if gg==g and tt=="defensive" and t-60<=u<=t]
            print("  %4.0f %-6s share %.2f orig %5.0fk dmg %5.0fk abs %4.0fk hp after %s of %s"%(t,role(p,g),d.get("original",0)/1466e3,d.get("original",0)/1e3,d.get("damage",0)/1e3,d.get("absorbed",0)/1e3,d.get("hp"),d.get("max_hp")),own)
