"""units.py: i1903nv's packs of every recorded decision (its `units`, places `SP`)."""
import base as B, math
R = B.R; NS = dict(C=__import__('collections'), math=math, re=__import__('re'), sys=__import__('sys'), R=R, Path=B.Path, TREE=B.TREE)
src = (B.TREE / 'docs/evidence/i1903nl/readers/choose.py').read_text().split("KY=", 1)[1].split("hp=lambda", 1)[0]; exec("KY=" + src, NS)
units, SP = NS['units'], NS['SP']
