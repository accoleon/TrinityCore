#!/usr/bin/env python3
"""The human's positioning for item 1640 (GM setup outside the mechanic): the client character is put beside the run's
puller every few seconds, so the run's human leash holds. Usage: follow.py <slice> <puller> [--for SECS] [--every S]"""
import argparse, subprocess, time
ap = argparse.ArgumentParser()
ap.add_argument("slice"); ap.add_argument("puller")
ap.add_argument("--for", dest="secs", type=int, default=900)
ap.add_argument("--every", type=float, default=3.0)
a = ap.parse_args()
end = time.time() + a.secs
while time.time() < end:
    r = subprocess.run(["./client.sh", a.slice, "type", f".appear {a.puller}"], capture_output=True, text=True)
    print(int(time.time() * 1000), "appear", a.puller, r.returncode, flush=True)
    time.sleep(a.every)
