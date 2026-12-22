#!/usr/bin/env python3
"""effects_table.py AUDIT PROBE BOT : one row per talent, hero talent and passive of a loadout: verdict, source, proof. AUDIT is the talent-audit list,
PROBE the talent probe's jsonl (the bot's values with and without the aura). Verdicts not taken from those two are in V, each with its reason."""
import json, re, sys
C, M, O, N, D = "wrong, corrected", "missing, corrected", "OPEN", "no effect here", "works from data"
no = (N, "no reader needed", "covenant, player-versus-player, other specialization or mount marker")
V = {i: no for i in (321076, 321077, 321078, 321079, 51986, 197147, 444005, 462061, 462062, 1256916, 463730, 428076, 462092, 462093)}
V.update({
 77513: (C, "client data, log", "Blood Shield left out what raises only the heal and got its cap: 50 % of maximum health (log ratio 0.90)"),
 114556: (M, "client data", "staged fatal hit of 1,068,783: the Shroud held and was healed off"),
 219786: (M, "client data", "Death Strike 40 to 35 Runic Power at 5 Bone Shield charges"),
 205723: (M, "client data", "Vampiric Blood 1.5 to 2.6 a minute staged (log 1.7)"),
 391517: (M, "client data, log", "paid nothing before; 150k plague damage gives a 901k shield"),
 458753: (M, "client data", "unit and script read; a proc on each parry"), 1265790: (M, "client data, SimulationCraft", "echo seen staged"),
 434157: (M, "client data", "script read: Visceral Strength 461130 on the end of Crimson Scourge"), 434136: (M, "client data", "script read"),
 374574: (M, "client data", "script read"), 1280658: (M, "client data, log", "Blood Plague up to 30 % more by missing health; unit test"),
 1265547: (M, "client data", "in effect staged"), 1265574: (M, "client data, SimulationCraft", "rune weapon share 0.32 to 0.40 by stacks; unit test"),
 458572: (M, "client data", "script read"), 377637: (M, "client data", "in effect staged"),
 81136: (C, "log", "procced at every chance; 0 procs in the log's 961 swings inside a Death and Decay; now needs none on the ground"),
 434260: (M, "client data, log", "no Blood Beast came for Blood; now with each Dancing Rune Weapon"),
 391458: (C, "client data", "ended with the area; now lasts as its text"), 434033: (C, "client data", "ended with the area; now lasts as its text"),
 48263: (C, "client data, party run i1903ks", "Death's Advance removed it (presence rule in SpellInfo.cpp)"),
 49028: (C, "client data, log", "share per hit and the weapon's own Blood Plague (median 2,189, log 2,183)"),
 49998: (C, "client data, log", "at the 7 % minimum 187-190k, log 187k; Rune of Sanguination added"),
 433011: (M, "client data, log", "with 114 of 114 logged Shields of the Righteous; its three echoes carry one factor of 2.45 fitted to the log (no source in the client data): 40.4k staged, log 43.1k"),
 433718: (M, "client data, log", "heal median 10.3k staged, log 11.8k"), 1271553: (M, "client data", "script read"),
 1271387: (M, "client data, log", "script read; the armaments' use is counted below"),
 1241358: (M, "client data, log", "Light of Dawn at 30 % after Word of Glory"), 1241805: (M, "client data, log", "absorb staged"),
 1277651: (M, "client data", "script read"), 1241945: (M, "client data", "script read"), 461278: (M, "client data", "script read"),
 1241958: (M, "client data", "script read"), 385414: (M, "client data", "count aura 400745 seen staged"),
 1271466: (M, "client data", "script read"), 432866: (M, "client data, log", "script read"), 1242008: (M, "client data, log", "two instant Holy Lights a wings"),
 461243: (C, "client data", "every beacon reduced damage without the talent"), 432964: (M, "SimulationCraft (0.55 a minute)", "no rate in the client data"),
 305394: (M, "client data, log", "log: both freed by one Blessing of Freedom"), 432802: (C, "client data, log", "works; Holy Bulwark's and Sacred Weapon's own effects were missing"),
 157047: (O, "client data", "Saved by the Light has no reader; 1.2M in the log"), 432821: (O, "client data", "Shared Resolve has no reader"),
 469886: (O, "client data", "Authoritative Rebuke has no reader"), 1277443: (O, "client data", "Armory of Light: the block chance has no reader; 1.7M in the log"),
 156910: (O, "log", "the player never cast a second beacon; Beacon of Faith's own beacon is not checked"),
 204054: (D, "client data", "radius 8 to 9.2 yd"), 434028: (D, "client data", "Death's Advance speed up 10; the trigger 434029's dummy is not read"),
})
audit, probe, bot = sys.argv[1:4]
P = {}
for l in open(probe):
    x = json.loads(l)
    if x.get("spell"): P.setdefault(x["spell"], x)
print(f"{bot}\nspell    name                               kind           verdict             source; proof")
cnt = {}
for l in open(audit):
    m = re.match(r"(\d+) +(.+?) +(class-passive|spec-passive|granted|hero|talent) +(script|core|referenced|dummy-unhandled)\b", l)
    if not m: continue
    i, name, kind, st = int(m[1]), m[2].strip(), m[3], m[4]
    diff = {k: v for k, v in (P.get(i, {}).get("diff") or {}).items() if not k.startswith(("aura_type", "hit_after")) and not k.endswith(".known")}
    meas = ", ".join(f"{k} {a if isinstance(a, int) else round(a, 1)} from {b if isinstance(b, int) else round(b, 1)}" for k, (a, b) in list(diff.items())[:2])
    if i in V: v, src, why = V[i]
    elif st == "script": v, src, why = "has a script", "the core's script", "there before this run, not measured again"
    elif st == "dummy-unhandled" and not meas: v, src, why = D, "client data", "the modifiers apply; the flagged effect names no spell of this loadout or is text only"
    else: v, src, why = D, "client data", "applied by the core"
    cnt[v] = cnt.get(v, 0) + 1
    print(f"{i:<8} {name[:34]:<34} {kind:<14} {v:<19} {src}; {why}" + (f"; measured: {meas}" if meas else ""))
X = {"deathknight-blood": [
 (1310372, "12.1 set 2 pieces: Blood Debt", "works from data", "log", "Marrowrend at 10 stacks grants Relentless Rider's Strength 1300369"),
 (1310571, "12.1 set 4 pieces: Bloody Demise", M, "client data, log", "46.0k staged, log 45.6k"),
 (326801, "Rune of Sanguination (enchant 6241)", M, "log", "no bot had Runeforging and its damage was missing; 1.2 at full health to 2.22"),
 (1297760, "trinket Voracious Heart of Ula'tek", "has a script", "the core's script", "used and its aura read; not compared in size"),
 (1310404, "trinket 281215", O, "", "not checked; the log's 1310414 has no measured partner here"),
 (1306624, "weapon Perfected Guillotine", "has a script", "the core's script", "procs staged; not compared in size")],
 "paladin-holy": [
 (54149, "12.1 set: Infusion of Light", O, "log", "155 of 222 logged Infusions have no source found; the set is the likely one"),
 (1291894, "trinket Soulcoiler Ritual Vessel", "has a script", "the core's script", "barrier absorbs staged"),
 (1295775, "trinket Preternatural Antivenom", M, "client data, log", "28.3M of logged healing; pool 346k times the healer's bonuses, log 392k-419k")]}
for i, name, v, src, why in X.get(bot, []):
    cnt[v] = cnt.get(v, 0) + 1
    print(f"{i:<8} {name[:44]:<49} {v:<19} {src}; {why}")
print("counts:", ", ".join(f"{k} {v}" for k, v in sorted(cnt.items())))
