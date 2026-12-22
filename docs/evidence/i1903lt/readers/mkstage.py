"""mkstage.py GROUP.stage SPOTS OUT.stage COPIES: lone copies of the group's Blood Death Knight and Holy Paladin; name + a (1 dummy) or h (8 dummies) + copy letter."""
import re,sys
src,spots,copies=open(sys.argv[1]).read(),iter(open(sys.argv[2]).read().split("\n")[10:]),int(sys.argv[4])
out=["# The group's Blood Death Knight and Holy Paladin, alone on flat spots.","","defaults","  goal none",""]
for b in re.split(r"\n(?=bot |party )",src):
    m=re.match(r"bot (\S+) \S+ \S+ (DeathKnight|Paladin) ",b)
    if not m: continue
    body=[l for l in b.rstrip().split("\n") if not re.match(r"\s*(\.bots give|keystone)",l)]
    for n in "ah":
        for c in "abcdefgh"[:copies]:
            new=m[1]+n+c
            out+=["\n".join(body).replace(m[1],new),"  at 1 "+next(spots),f"  .bots strategy {new} native",""]
open(sys.argv[3],"w").write("\n".join(out))
