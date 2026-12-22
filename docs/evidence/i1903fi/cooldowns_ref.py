import sys,collections
from pathlib import Path; sys.path[:0]=[str(Path(__file__).resolve().parent.parent/'i1903eu'),str(Path(__file__).resolve().parent)]
import pack_lib as L
sp=L.mpc.Spells(); r=L.mpc.resolve_ref("26582959",L.mpc.WclCache(L.RT/"cache"/"warcraftlogs")); act,ab=r.master(); pl=r.players()
W=("Rallying","Fortify","Feint","Cloak","Evasion","Barkskin","Survival","Die by","Astral","Spirit Link","Healing Tide","Ascend","Defensive St","Spell Refl","Ignore","Crimson","Celestial Inf","Purifying","Expel","Imperial","Avatar","Berserk","Incarn","Adrenaline","Bloodlust","Heroism","Potion","Leg Sweep","Ring of","Storm Bolt","Roar","Capac","Thunder","Impending","Bladestorm","Blade Rush","Ancestral Guid","Unleash","Nature's Swift","Stormstream","Healing Stream","Earthen","Stone Bul","Wind Barrier","Invoke","Dampen","Diffuse","Zen","Exploding Keg","Frenzied","Regrowth","Bear","Renewal","Primordial","Keeper","Killing Spree","Soulcoil","Ritual")
for e in r.events("Casts","Friendlies",15,230):
    n=ab.get(e["abilityGameID"]) or sp.name(e["abilityGameID"]) or '?'
    if e["type"]=="cast" and e.get("sourceID") in pl and any(w in n for w in W) and 'Purifying' not in n: print(f"{r.fs(e['timestamp']):.0f} {pl[e['sourceID']]['spec'].split('-')[1][:5]} {n}",end='; ')
