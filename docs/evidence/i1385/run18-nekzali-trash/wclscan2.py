import gzip, json, os, sys, collections
d = sys.argv[1]
c = collections.Counter(); n = 0; seen=set()
for f in os.listdir(d):
    try: j = json.load(gzip.open(os.path.join(d, f)))
    except Exception: continue
    r = (j.get("data") or {}).get("reportData", {}).get("report") if isinstance(j.get("data"), dict) else None
    if not r or not r.get("fights") or r.get("code") in seen: continue
    fights = r["fights"]
    for i, ft in enumerate(fights):
        if ft.get("encounterID") == 3470 and ft.get("difficulty") == 1:
            seen.add(r["code"])
            # LFR wing 1 = the report's first fights; trash between start-of-report/previous boss and this pull
            prev = []
            for x in fights[:i][::-1]:
                if x.get("encounterID"): break
                prev.append((x.get("name"), round((x["endTime"]-x["startTime"])/1000), round((ft["startTime"]-x["endTime"])/1000)))
            n += 1
            print(r["code"], "first_fight" if i==0 or all(not x.get("encounterID") for x in fights[:i]) else "", prev[::-1])
            break
print("reports:", n)
