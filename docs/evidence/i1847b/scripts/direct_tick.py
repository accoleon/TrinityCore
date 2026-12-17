"""Twin Fangs raid finder: direct and periodic player damage events a second on the twins before, during and after the first submerge (Warcraft Logs)."""
import sys, collections
src = open(sys.argv[1]).read().split('for r in RES:')[0]
exec(src)
for r in RES:
    if r["difficulty"] != "raid-finder": continue
    code, fid = r["code"], r["fight"]; t0 = FIGHTS[code][str(fid)]["startTime"]
    dmg = [e for e in events(code, fid, t0 + 155000, t0 + 178000, "DamageDone") if e.get("type") == "damage"]
    tot = collections.Counter(e["targetID"] for e in dmg); twins = {t for t, _ in tot.most_common(2)}
    def w(a, b):
        d = [e for e in dmg if e["targetID"] in twins and a <= (e["timestamp"] - t0) / 1000 < b]
        tk = sum(1 for e in d if e.get("tick")); return f"{(len(d) - tk) / (b - a):.0f} direct/s {tk / (b - a):.0f} tick/s"
    print(f"{code}#{fid}: 158-162 {w(158, 162)} | 166-168 {w(166, 168)} | 170-174 {w(170, 174)}")
