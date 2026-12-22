import sys,collections
from pathlib import Path; sys.path[:0]=[str(Path(__file__).resolve().parent.parent/'i1903eu'),str(Path(__file__).resolve().parent)]
import pack_lib as L
from projlib import HP
N={241808:'Matr',241809:'Year',241813:'Gath',241814:'Tend',241816:'Strk',245855:'SPIR'}
for sel in ("26582959","27596246","27681167","27700909","22980036"):
    s=L.ref(sel); l=sorted((v for v in s.life.values() if v[3] in HP and v[2]>5e5 and v[0]<112),key=lambda v:v[1])
    print(L.REFS[sel],' '.join(f"{N[v[3]]}:{v[0]:.0f}-{v[1]:.0f}/{v[2]/1e6:.0f}" for v in l))
