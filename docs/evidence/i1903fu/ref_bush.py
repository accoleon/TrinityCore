"""The stored runs' Berry Bush: who controls the Keen-Eyed Striker 245752 and when, the berries' cast (1239001), the Striker's first damage taken and its death.

usage: python3 ref_bush.py        (reads the cached Warcraft Logs events as ../i1903dc/ref_spirits.py does)"""
import sys
from pathlib import Path
src = (Path(__file__).resolve().parent.parent / "i1903dc" / "ref_spirits.py").read_text()
head = src[:src.index("    units = {}\n")]; head = head[:head.index("    dmg = [")].replace("summary = {}", "")
sys.argv = ["ref_spirits.py", "11000565:4166.99:-5071.39", "--until", "700"]
CONTROL = {6770: "Sap", 217832: "Imprison", 115078: "Paralysis", 107570: "Storm Bolt", 115546: "Provoke"}
print("| run | control of the Striker | berries | first damage on it | it dies |\n|---|---|---|---|---|")
exec(compile(head + '''    st = [a for a, x in actors.items() if x.get("gameID") == 245752]; T = lambda x: (x["timestamp"] - t0) / 1000; end3 = min(f["endTime"], t0 + 130000)
    cs = [x for x in events(code, fid, "Casts", t0, end3) if x["type"] == "cast"]
    ctl = [f"{CONTROL[x['abilityGameID']]} {T(x):.1f}" for x in cs if x.get("targetID") in st and x.get("abilityGameID") in CONTROL]
    use = [f"{T(x):.1f}" for x in cs if x.get("abilityGameID") == 1239001]
    hit = [T(x) for x in events(code, fid, "DamageDone", t0, f["endTime"], ", hostilityType: Friendlies, includeResources: true") if x.get("type") == "damage" and x.get("targetID") in st and x.get("amount")]
    dead = [T(x) for x in events(code, fid, "Deaths", t0, f["endTime"], ", hostilityType: Enemies") if x.get("targetID") in st]
    print(f"| +{d['mythic_level']} {d['run_id']} | {', '.join(ctl[:2]) or '-'} | {', '.join(use) or 'not logged'} | {f'{min(hit):.1f}' if hit else 'none'} | {f'{dead[0]:.1f}' if dead else '-'} |")
''', "ref_bush", "exec"))
