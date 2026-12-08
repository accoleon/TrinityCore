# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.1,<9", "plumbum>=2.0,<3", "numpy>=2,<3", "websockets>=13,<17"]
# ///
import sys; sys.path.insert(0, "/tmp/i1591"); from load import dr
ok = bad = 0
for line in open(sys.argv[1]):
    cid = int(line)
    try:
        html = dr.fetch_page(dr.DEFAULT_CACHE, cid); ok += 1
        print(cid, "ok", len(html), flush=True)
    except Exception as e:
        bad += 1; print(cid, "ERR", e, flush=True)
        if bad >= 3: break
print("ok", ok, "bad", bad)
