"""Unholy damage per ability group, k/s, mean of each wave's pulls, against vNkXcCVTYx2p8BZD#1 (retail-unholy-abilities.txt).
usage: python3 gap_table.py DB before=1,2,3 after=10,11,12"""
import sqlite3, sys, collections
db = sys.argv[1]
waves = [(a.split('=')[0], [int(x) for x in a.split('=')[1].split(',')]) for a in sys.argv[2:]]
G = [("Lord of the Dead (Necrotic Bolt 1297086)", 22.9, lambda e, s: e == 264321),
     ("Perfected Guillotine 1306624", 17.2, lambda e, s: e == 0 and s == 1306624),
     ("Dread Plague + Erupt 1240996/1241171", 11.7, lambda e, s: e == 0 and s in (1240996, 1241171)),
     ("Putrefy 390220/1277016", 9.3, lambda e, s: e == 0 and s in (390220, 1277016)),
     ("Melee", 9.3, lambda e, s: e == 0 and s == 0),
     ("Blood Beast (434574, melee, Blood Eruption 434246)", 9.1, lambda e, s: e == 217228 or (e == 0 and s == 434246)),
     ("Virulent Plague + Erupt 191587/1241167", 9.1, lambda e, s: e == 0 and s in (191587, 1241167)),
     ("Lesser Ghoul 237409 (melee, Claw, Death Order, Ruptured Viscera)", 8.4, lambda e, s: e == 237409),
     ("Magus of the Dead 163366", 7.2, lambda e, s: e == 163366),
     ("Venomfang 1306635/1306639", 5.0, lambda e, s: e == 0 and s in (1306635, 1306639)),
     ("Vampiric Strike 433895", 4.4, lambda e, s: e == 0 and s == 433895),
     ("Abomination 149555", 4.2, lambda e, s: e == 149555),
     ("Risen Ghoul 26125 (melee, Claw, Sweeping Claws)", 3.6, lambda e, s: e == 26125),
     ("Epidemic 212739", 2.9, lambda e, s: e == 0 and s == 212739),
     ("Necrotic Coil 1242172/1242178 (retail: Graveyard 1.8)", 1.8, lambda e, s: e == 0 and s in (1242172, 1242178)),
     ("Festering Strike + Scythe 85948/458128", 2.7, lambda e, s: e == 0 and s in (85948, 458128)),
     ("Soul Reaper 343294", 1.8, lambda e, s: e == 0 and s == 343294),
     ("Scourge Strike 55090", 1.2, lambda e, s: e == 0 and s == 55090),
     ("Devour Morsel 1305374", 0.0, lambda e, s: e == 0 and s == 1305374)]
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
res = {}
for tag, encs in waves:
    acc = collections.Counter(); tot = 0.0
    for e in encs:
        d = c.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0]
        for se, sp, am in c.execute("select s.source_entry,s.spell,s.amount from encounter_spell s join encounter_player p on p.encounter=s.encounter "
                                    "and p.guid=s.guid where s.encounter=? and p.spec=252 and s.kind='damage'", (e,)):
            k = next((g[0] for g in G if g[2](se, sp)), 'other')
            acc[k] += am / d / 1000 / len(encs); tot += am / d / 1000 / len(encs)
    res[tag] = (acc, tot)
print(f"{'ability (k/s)':<66}{'retail':>8}" + ''.join(f"{t:>8}" for t, _ in waves))
for name, retail, _ in G + [('other', 0.0, None)]:
    print(f"{name:<66}{retail:8.1f}" + ''.join(f"{res[t][0][name]:8.1f}" for t, _ in waves))
print(f"{'total':<66}{131.5:8.1f}" + ''.join(f"{res[t][1]:8.1f}" for t, _ in waves))
