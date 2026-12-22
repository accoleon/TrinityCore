"""Share of our 28 yd arena floor outside every Echo shape (spot clearance 2 yd), in the logged Echo fields of i1903j."""
import re,subprocess,math,ast
C=(4996,-4849,28)
for l in subprocess.run(["python3","fields.py"],capture_output=True,text=True).stdout.splitlines():
    f=ast.literal_eval(re.search(r"\[\(.*?\)\]",l)[0]); g=[(C[0]+x,C[1]+y) for x in range(-28,29) for y in range(-28,29) if math.hypot(x,y)<=28]
    sh=lambda r:100*sum(all(math.hypot(a-x,b-y)>r+2 for x,y in f) for a,b in g)/len(g)
    print(l[:12],"i"+l.split()[1],len(f),"Echoes: reach old 7.5 -> new 3.0 yd %.0f%% -> %.0f%%; Maul cast area old 13.5 -> new 9.5 yd %.0f%% -> %.0f%%"%(sh(7.5),sh(3.0),sh(13.5),sh(9.5)))
