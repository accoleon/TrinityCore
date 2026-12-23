"""collect_mj.py : i1903ml's collect.py on mj.sqlite, the decompressed i1903mj database (run in WORKDIR, with click and zstandard); writes bosses.pkl."""
import os
import sys,pickle
sys.path[:0]=[os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../i1903ml/readers')]
from pathlib import Path
import collect as K
src=open(K.__file__).read().replace("('ks.sqlite','ky.sqlite','t/lc.sqlite','t/kp.sqlite','t/lg.sqlite')","('mj.sqlite',)")
K.W=Path('.');exec(compile(src.split("if __name__")[0].split("def ours")[1].join(["def ours",""]),'o','exec'),K.__dict__)
r=K.refs();o=K.ours();pickle.dump((r,o),open('bosses.pkl','wb'));print(len(r),len(o))
