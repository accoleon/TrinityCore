"""Divine Guidance's part of the healer's effective healing and of its damage, ours and log; the crit share of its heals."""
from lib import *
F, D = .632 / 1.19, 1 / 1.19
for P in parties():
    h = our_healer(P); H = kinds(P, h, "heal", "done", P.start, P.last); A = kinds(P, h, "damage", "done", P.start, P.last)
    t = sum(x["effective"] for _, _, x in H); g = [x for _, _, x in H if x["spell"] == 1310389]; e = sum(x["effective"] for x in g)
    # the effective part of a smaller heal: at most the health that was missing
    e2 = sum(min(x["effective"], x["amount"] * F) for x in g)
    d = sum(x["amount"] for _, _, x in A); dg = sum(x["amount"] for _, _, x in A if x["spell"] == 433808)
    print(P.suffix, P.level, f"healing {t/1e6:.0f}M, Divine Guidance {e/1e6:.1f}M = {100*e/t:.1f} %, after {e2/1e6:.1f}M (-{100*(e-e2)/t:.1f} % of all) | damage {d/1e6:.0f}M, Divine Guidance {100*dg/d:.1f} %, after -{100*dg*(1-D)/d:.1f} %")
for run in RUNS[:1]:
    r = ref(run); h = healer(r); H = [e for e in r.events("Healing", check=False) if e.get("sourceID") == h and "amount" in e]; A = [e for e in r.events("DamageDone") if e.get("sourceID") == h and "amount" in e]
    print(run, f"healing: Divine Guidance {100*sum(e['amount'] for e in H if e['abilityGameID']==1310389)/sum(e['amount'] for e in H):.1f} % | damage: {100*sum(e['amount'] for e in A if e['abilityGameID']==433808)/sum(e['amount'] for e in A):.1f} %")
