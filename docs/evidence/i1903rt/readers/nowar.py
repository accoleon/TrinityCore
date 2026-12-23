"""nowar.py: in the stored logs of +21 and up, the dealers' single-target casts while a Totemcaller and no Warbringer lives (3 or more alive), by entry, over an even share"""
import re
src=open('logs13.py').read()
src=src.replace("if k not in al or len(al)<3: continue","if k not in al or len(al)<3: continue\n        es={ent(h[0]) for h in al}\n        if 245143 not in es or 245146 in es: continue")
exec(src)
