import sys
p = "/home/accoleon/wowmidnight/tools/wcl-ref/wcl-ref"
src = open(p).read().replace('REF_DIR = ROOT / "docs" / "reference" / "wcl"', 'REF_DIR = __import__("pathlib").Path("/tmp/i1716dr4ref")', 1)
sys.argv = ["wcl-ref"] + sys.argv[1:]
g = {"__name__": "__main__", "__file__": p}
exec(compile(src, p, "exec"), g)
