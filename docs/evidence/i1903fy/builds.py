"""builds.py: per reference fight the hero tree and the choices its log shows, casts a minute of the majors, item level, stats, trinkets, potion and flask; whole fight."""
from split import *
from collections import Counter
MARK = {"Feral": {"Druid of the Claw": ("Ravage", "Dreadful Wound"), "Wildstalker": ("Bloodseeker Vines", "Bursting Growth"), "Frantic Frenzy": ("Frantic Frenzy",), "Convoke": ("Convoke the Spirits",), "Moonfire": ("Moonfire", "Lunar Inspiration"), "Incarnation": ("Incarnation: Avatar of Ashamane",)},
        "Outlaw": {"Trickster": ("Unseen Blade", "Coup de Grace", "Dispatch (Coup de Grace)"), "Fatebound": ("Fatebound Coin (Tails)", "Fatebound Coin (Heads)", "Lucky Coin", "Fatebound Coin"), "Killing Spree": ("Killing Spree",), "Ambush": ("Ambush",), "Keep It Rolling": ("Keep It Rolling",), "Preparation": ("Preparation",)}}
def marks(q, spec):
    ab = Counter(N.get(x[1]) for x in q.dmg) + Counter(N.get(c[1]) for c in q.casts) + Counter(N.get(b[2]) for b in q.buffs)
    return [k for k, v in MARK[spec].items() if sum(ab[n] for n in v) >= 5]
if __name__ == "__main__":
    for spec in FULL:
        print(spec)
        for q in ref_runs(spec):
            i = q.info; aur = [a.get("name") or N.get(a.get("ability")) for a in i.get("auras", [])]
            print(f"  {q.label:26s} {q.dps / 1e3:4.0f}k ilvl {q.ilvl:.0f} AP {q.ap:.0f} haste {i.get('hasteMelee')} crit {i.get('critMelee')} mastery {i.get('mastery')} vers {i.get('versatilityDamageDone')} set {Counter(g.get('setID') for g in i.get('gear', []) if g.get('setID'))} trinkets {[g['id'] for g in i.get('gear', [])[12:14]]} {marks(q, spec)}")
