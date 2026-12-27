"""run.py READER ARCHIVE ...: runs a reader of this directory under `python3 -I` with its imports."""
import sys, os
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here); sys.dont_write_bytecode = True
name = sys.argv[1]; sys.argv = sys.argv[1:]
path = os.path.join(here, name + ".py")
exec(compile(open(path).read(), path, "exec"), {"__file__": path, "__name__": "__main__"})
