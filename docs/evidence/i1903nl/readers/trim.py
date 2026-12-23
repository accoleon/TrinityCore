"""trim.py PICKLES: drop a party's events after its run ended (the run row `end`), so a key stood down on its wipe policy does not read the bots' later questing."""
import sys, os, pickle
for f in sorted(os.listdir(sys.argv[1])):
    if not (len(f) == 6 and f.endswith(".pkl")): continue
    P = pickle.load(open(f"{sys.argv[1]}/{f}", "rb")); e = next((x for x in P["ev"] if x[2] == "run" and x[3] == "end"), None)
    live = {x[1] for x in P["ev"] if x[2] == "damage" and x[3] == "done"}; dead = [g for g in P["mem"] if g not in live]
    if dead:
        for g in dead: del P["mem"][g]
        P["ev"] = [x for x in P["ev"] if x[1] not in dead]; pickle.dump(P, open(f"{sys.argv[1]}/{f}", "wb"), -1); print(f[:2], "members of an earlier staging left out:", len(dead))
    if e:
        P["ev"] = [x for x in P["ev"] if x[0] <= e[0] + 1]; pickle.dump(P, open(f"{sys.argv[1]}/{f}", "wb"), -1)
        print(f[:2], "run ended at %.0f s:" % e[0], e[4].get("ended_by"), e[4].get("why", "")[:200])
