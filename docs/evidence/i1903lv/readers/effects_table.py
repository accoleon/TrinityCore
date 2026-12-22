#!/usr/bin/env python3
"""effects_table.py AUDIT: one row per effect of the logged Guardian's loadout: verdict, source, reason. AUDIT is the talent-audit list. V holds the
verdicts that were read against the client data's text; a row outside it is applied by the core from its aura types, or has a script that was
there before and was not measured."""
import re, sys
R, C, M, O, N = "right", "wrong, corrected", "missing, corrected", "OPEN", "no effect here"
V = {i: (N, "client data", "marker, other form or other specialization") for i in (228545, 1229376, 125972, 159456, 276029, 276012, 321076,
     321077, 321078, 321079, 343238, 462069, 462071, 1256993, 197490, 405834, 5225, 18960, 50769, 340004, 340010, 340013, 340014, 5176, 433831)}
V.update({
 77758: (C, "client data, log", "an extra Thrash of Flashing Claws comes 0.5 s later as its own cast; cast ones alone give a Star Cascade"),
 213764: (R, "client data", "not cast with Lunar Calling, as in the log (0 casts)"),
 429520: (M, "client data", "Galactic Guardian's Moonfire gives the higher Rage of 430581"),
 429523: (C, "client data, log", "Thrash is Arcane: Fury of Nature now counts for it"),
 429530: (R, "client data", "8 % for Guardian: 20 less 12 by the specialization aura 137010"),
 429533: (C, "client data", "3 % (6 % Arcane) less damage taken was on every bear; now with the talent, and after a login too"),
 429536: (M, "client data", "effects 13 to 16 of 102558 now need the talent"), 429538: (M, "client data", "effect 7 of Moonfire's debuff now needs the talent"),
 1271261: (C, "client data", "Lunar Beam's effects 5 to 7 were on without the talent"), 1271206: (M, "client data, log", "Star Cascade came for Balance only; 120 % Starsurge, log 0.47 a cast Thrash"),
 424058: (M, "client data, log", "Boundless Moonlight: leech of damage done in the beam, 425217"), 424113: (R, "client data", "Lunar Beam lasts 3 s more; its other modifiers apply"),
 429539: (R, "client data", "Lunar Beam's cooldown 20 s shorter"), 429532: (R, "client data", "the core's script"), 429668: (R, "client data", "modifiers of Lunar Beam apply"),
 1271305: (R, "client data", "modifiers of Maul and Lunar Beam apply"),
 192081: (C, "client data", "its mastery effect was on without Gift of an Ancient Guardian"), 1251876: (C, "client data", "see Ironfur"),
 393611: (R, "client data, log", "Ironfur 7 s to 9 s; the log's stacks last 9 s"), 393618: (R, "client data", "modifier applies"),
 22842: (O, "log", "tick 9.6 % of maximum health, log 9.9 %: healing taken auras (Verdant Heart 20, Natural Recovery 4) do not add up in the core; the largest one counts"),
 377811: (M, "client data", "Innate Resolve: more healing by missing health; second charge applied"), 1278789: (M, "client data, log", "overhealing of Frenzied Regeneration becomes a shield, 1278800; 17 % of the log's healing"),
 377847: (R, "client data", "the core's script"), 377210: (C, "client data, log", "Ursoc's Fury left out the Thrash bleed and replaced its shield; now adds up to 30 % of maximum health"),
 377796: (O, "log", "see Frenzied Regeneration"), 301768: (O, "log", "see Frenzied Regeneration"), 33873: (C, "client data", "Ursoc's Fury's shield now follows it"),
 203962: (C, "client data", "Rage was given per bleed tick; now 3 for each bleeding enemy, up to 5, at each pulse"),
 5487: (C, "client data", "no Rage for melee attacks taken: 3 each, at most one in 0.75 s"),
 102558: (C, "client data", "did not reset Mangle, Thrash and Growl; 4-piece extension; Wild Guardian"), 50334: (C, "client data", "see Incarnation"),
 1269619: (C, "client data, log", "Wild Guardian: spirit, its attacks (1308093), Rampant Thorn, Vicious Brambles, Dream Conduit"),
 1278886: (M, "client data", "Dream Guide: Regrowth from the group's hits"), 393414: (M, "client data", "Ursoc's Guidance: Rage spent shortens Incarnation"),
 393427: (C, "client data, log", "Flashing Claws: 20 %, may chain"), 1251406: (M, "client data", "Persistence 1251407"),
 370695: (C, "client data, log", "10 % at each rank; now 15 or 30, and on Thrash with Lunar Calling"), 238049: (C, "client data", "effect 5 of Moonfire's debuff now needs the talent"),
 8921: (O, "log", "hit right (0.97 of the log); its tick is 0.79 of the log. Coefficients 0.212 and 0.184 are DB2's and SimulationCraft's; no modifier of the tick alone is in either"),
 102401: (O, "client data", "the bear's charge 16979 was not checked; no rotation row casts it (log 4 casts)"),
 132469: (R, "client data", "triggers 61391"), 102793: (R, "client data", "the core's area trigger; not measured"), 6807: (R, "client data, log", "1.0 to 1.2 of the log"),
 33917: (R, "client data, log", "1.09 of the log before armour"), 449191: (R, "client data", "modifiers of Barkskin and Survival Instincts apply"),
 159195: (R, "client data", "heal and health, with 155783"), 155783: (R, "client data", "the core's script; health and healing by mastery"),
})
cnt = {}
def row(i, name, kind, v, src, why):
    cnt[v] = cnt.get(v, 0) + 1
    print(f"{i:<8} {name[:34]:<34} {kind:<14} {v:<19} {src}; {why}")
print("spell    name                               kind           verdict             source; reason")
for l in open(sys.argv[1]):
    m = re.match(r"(\d+) +(.+?) +(active|class-passive|spec-passive|granted|hero|talent) +(\S+)", l)
    if not m: continue
    i, st = int(m[1]), m[4]
    v = V.get(i) or (("has a script", "the core's script", "there before; read, not measured") if st in ("script", "referenced") else (R, "client data", "applied by the core from its effects"))
    row(i, m[2].strip(), m[3], *v)
for x in (
 (1296607, "12.1 set 2 pieces, 1301286", "set", M, "client data", "Thrash gives the next Mangle 100 % more"),
 (1296608, "12.1 set 4 pieces, 1310213", "set", M, "client data", "Thrash in Incarnation adds 0.5 s, at most 5 s a use"),
 (1310404, "Twisted Horror's Tendril 281215", "trinket", "has a script", "the core's script", "damage 1310209: 1.05 to 1.10 of the log"),
 (1297761, "Voracious Heart 270175", "trinket", "has a script", "the core's script", "damage 1305374: 1.24 of the log's mean"),
 (1310082, "Acidbrood Scourge 281029", "ring", "has a script", "the core's script", "damage 1310088: 0.99 to 1.02 of the log"),
 (1317582, "trinket or embellishment buff", "item", "has a script", "the core's script", "not measured"),
 (1307923, "trinket or embellishment buff", "item", "has a script", "the core's script", "not measured"),
 (1229746, "Arcanoweave", "embellishment", "has a script", "the core's script", "not measured"),
 (1295132, "Liquid Luster", "consumable", "has a script", "the core's script", "not in the stage; the i1903kt stage's potions are"),
 (1287555, "Core Rune: 1287663, 1286970", "rune", "has a script", "the core's script", "0.93 and 1.02 of the log"),
 (1325140, "Rune of Unleashed Fire's inferno", "rune", O, "log", "no server code for it or its heal 1325540: 1.1 % of the log's damage, 0.7 % of its healing"),
 (1297652, "Rite of the Hash'ey, enchant 8689", "weapon", O, "client data, log", "the passive is on the bot; no server code for its proc 1297654, no rite buff seen in the bot's events, 1297655 and 1297663 to 1297665 are in the log"),
 (1236701, "Eyes of the Eagle, enchant 7967", "enchant", R, "client data", "critical damage and healing 2 %, read on the bot"),
 (1242754, "Empowered Hex of Leeching, 7961", "enchant", O, "client data", "the proc aura is on the bot; its heal 1242760 was not seen in the bot's events"),
 (1315101, "Heat Wave, enchant 8729", "enchant", N, "client data", "works in delves only"),
 (1287978, "speed rune", "rune", O, "log", "not checked"),
 (274838, "Feral Frenzy's hits and bleed", "talent", O, "log", "0.5 % of the log's damage, from Heart of the Wild in Cat Form; no rotation row")): row(*x)
print("counts:", ", ".join(f"{k} {v}" for k, v in sorted(cnt.items())))
