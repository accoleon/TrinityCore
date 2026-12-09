#!/usr/bin/env python3
"""Rewrite the offensive tail of the item 1385 DPS spec files from the pristine copy in the repo root."""
import re, sys
SRC = "/home/accoleon/wowmidnight/bot_rotations_dsl/native/"
DST = "/home/accoleon/wowmidnight/stacks/active/i1385j/dsl/bot_rotations_dsl/native/"

def DEF(i, extra=""):
    return (f"when knows({i}) and ready({i}) and in_combat{extra} and not own_aura_up({i}) and not weapon_imbued({i}) "
            f"and not poison_class_up({i}) and not heal_not_needed({i}) and not dot_still_running({i}) -> cast {i}")

def rule(cond, action):
    return f"when {cond} -> {action}"

def build(name, keep, tail, keep_ranges=()):
    lines = open(SRC + name + ".dsl").read().split("\n")
    out = lines[:keep]
    for a, b in keep_ranges:
        out += lines[a - 1:b]
    out += [t for t in tail.strip("\n").split("\n")]
    open(DST + name + ".dsl", "w").write("\n".join(out) + "\n")

# ---- Balance --------------------------------------------------------------------------------
build("102_balance", 26, f"""
# Item 1385: Sunfire 93402 and Moonfire 8921 are dummy casts (the DoT auras are 164815 and 164812), so
# dot_still_running never held and Sunfire was recast every GCD. The DoT rules read the aura; Starsurge
# spends Astral Power above the fillers; Wrath and Starfire fill.
{rule("knows(93402) and ready(93402) and in_combat and target_aura_remaining(164815) <= 5400", "cast 93402")}
{rule("knows(8921) and ready(8921) and in_combat and target_aura_remaining(164812) <= 4800", "cast 8921")}
{DEF(205636)}
{DEF(194223)}
{DEF(202770, " and target_enemies_within(8) >= 1")}
{rule("knows(191034) and ready(191034) and in_combat and affordable(191034) and target_enemies_within(8) >= 3", "cast 191034")}
{DEF(1233346)}
{DEF(391528)}
{DEF(88747)}
{DEF(274281)}
{rule("knows(78674) and ready(78674) and in_combat and affordable(78674)", "cast 78674")}
{rule("knows(194153) and ready(194153) and in_combat and target_enemies_within(8) >= 3", "cast 194153")}
{rule("knows(190984) and ready(190984) and in_combat", "cast 190984")}
{rule("knows(194153) and ready(194153) and in_combat", "cast 194153")}
""")

# ---- Destruction ----------------------------------------------------------------------------
build("267_destruction", 36, f"""
# Item 1385: Corruption 172 resolves to Wither 445468, whose DoT aura is 445474 (Corruption's is 146739): the
# refresh gate reads whichever aura is on the target. Chaos Bolt and Conflagrate spend before the filler;
# Incinerate is the filler.
{DEF(152108)}
{rule("knows(172) and ready(172) and in_combat and target_aura_remaining(445474) <= 5400 and target_aura_remaining(146739) <= 5400", "cast 172")}
{rule("knows(348) and ready(348) and in_combat and affordable(348) and target_aura_remaining(157736) <= 4500", "cast 348")}
{DEF(1122)}
{DEF(442726)}
{rule("knows(5740) and ready(5740) and in_combat and affordable(5740) and target_enemies_within(8) >= 3 and not has_aura(5740)", "cast 5740")}
{rule("knows(1214467) and ready(1214467) and in_combat and affordable(1214467) and target_enemies_within(8) >= 3 and not has_aura(1214467)", "cast 1214467")}
{DEF(196447)}
{rule("knows(17962) and ready(17962) and in_combat", "cast 17962")}
{rule("knows(116858) and ready(116858) and in_combat and affordable(116858)", "cast 116858")}
{rule("knows(17877) and ready(17877) and in_combat and affordable(17877) and target_hp_pct <= 20", "cast 17877")}
{rule("knows(6353) and ready(6353) and in_combat and affordable(6353)", "cast 6353")}
{rule("knows(29722) and ready(29722) and in_combat", "cast 29722")}
{rule("knows(686) and ready(686) and in_combat and not knows(29722)", "cast 686")}
""")

# ---- Devastation ----------------------------------------------------------------------------
build("1467_devastation", 20, f"""
# Item 1385: Azure Strike only on 2+ targets or on the move; Living Flame is the filler; Disintegrate
# and Pyre spend Essence.
{DEF(364342)}
{DEF(375087)}
{DEF(357208, " and self_mana_pct >= 0")}
{DEF(370553)}
{DEF(359073)}
{rule("knows(357210) and ready(357210) and in_combat and target_enemies_within(8) >= 3", "cast 357210")}
{rule("knows(357211) and ready(357211) and in_combat and victim and affordable(357211) and target_enemies_within(10) >= 3", "cast 357211 victim")}
{rule("knows(356995) and ready(356995) and in_combat and affordable(356995) and not is_moving", "cast 356995")}
{rule("knows(362969) and ready(362969) and in_combat and (is_moving or target_enemies_within(8) >= 2)", "cast 362969")}
{rule("knows(361469) and ready(361469) and in_combat and not is_moving", "cast 361469")}
{rule("knows(362969) and ready(362969) and in_combat", "cast 362969")}
""")

# ---- Elemental ------------------------------------------------------------------------------
build("262_elemental", 32, f"""
# Item 1385: Flame Shock refresh, Stormkeeper, Maelstrom spenders, Lava Burst, then Lightning Bolt;
# Chain Lightning and Earthquake only on 2+ targets.
{rule("knows(470411) and ready(470411) and victim and in_combat and target_aura_remaining(188389) <= 5400", "cast 470411 victim")}
{DEF(191634)}
{DEF(114050)}
{DEF(443454)}
{rule("knows(117014) and ready(117014) and in_combat and affordable(117014)", "cast 117014")}
{rule("knows(61882) and ready(61882) and in_combat and affordable(61882) and target_enemies_within(8) >= 2", "cast 61882")}
{rule("knows(462620) and ready(462620) and in_combat and affordable(462620) and target_enemies_within(8) >= 2", "cast 462620")}
{rule("knows(8042) and ready(8042) and in_combat and affordable(8042) and target_enemies_within(8) < 2", "cast 8042")}
{rule("knows(51505) and ready(51505) and in_combat", "cast 51505")}
{rule("knows(188443) and ready(188443) and in_combat and target_enemies_within(10) >= 2", "cast 188443")}
{DEF(462757)}
{rule("knows(188196) and ready(188196) and in_combat", "cast 188196")}
""")

# ---- Arms -----------------------------------------------------------------------------------
build("71_arms", 29, f"""
# Item 1385: Colossus Smash, Execute, Mortal Strike, Overpower spend Rage first; Rend only refreshes
# (aura 388539); Cleave and Whirlwind only on 3+ targets; Slam (Heroic Strike) only at 60 percent Rage.
{rule("knows(260708) and ready(260708) and in_combat and target_enemies_within(8) >= 2", "cast 260708")}
{DEF(107574)}
{DEF(167105)}
{DEF(262161)}
{DEF(228920)}
{DEF(436358)}
{rule("knows(163201) and ready(163201) and in_combat and affordable(163201)", "cast 163201")}
{rule("knows(12294) and ready(12294) and in_combat and affordable(12294)", "cast 12294")}
{rule("knows(772) and ready(772) and in_combat and affordable(772) and target_aura_remaining(388539) <= 4000", "cast 772")}
{rule("knows(7384) and ready(7384) and in_combat and affordable(7384)", "cast 7384")}
{rule("knows(845) and ready(845) and in_combat and affordable(845) and target_enemies_within(8) >= 3", "cast 845")}
{rule("knows(1680) and ready(1680) and in_combat and affordable(1680) and target_enemies_within(8) >= 3", "cast 1680")}
{DEF(227847)}
{rule("knows(1464) and ready(1464) and in_combat and power_pct(1) >= 60 and affordable(1464)", "cast 1464")}
{DEF(57755)}
""")

# ---- Outlaw ---------------------------------------------------------------------------------
build("260_outlaw", 28, f"""
# Item 1385: Sinister Strike builds; Pistol Shot only on an Opportunity proc (195627); Dispatch (2098) is
# the finisher beside Between the Eyes; the cooldowns follow SimulationCraft.
{DEF(1214909)}
{DEF(13750)}
{rule("knows(13877) and ready(13877) and in_combat and not has_aura(13877) and target_enemies_within(8) >= 2", "cast 13877")}
{DEF(271877)}
{DEF(51690)}
{DEF(1277933)}
{DEF(8676)}
{rule("knows(315341) and ready(315341) and in_combat and affordable(315341) and power(4) >= max_power(4) - 1", "cast 315341")}
{rule("knows(2098) and ready(2098) and in_combat and affordable(2098) and power(4) >= max_power(4) - 1", "cast 2098")}
{rule("knows(196819) and ready(196819) and in_combat and affordable(196819) and not knows(2098) and power(4) >= max_power(4) - 1", "cast 196819")}
{rule("knows(185763) and ready(185763) and in_combat and affordable(185763) and has_aura(195627)", "cast 185763")}
{rule("knows(193315) and ready(193315) and in_combat and affordable(193315)", "cast 193315")}
""")

# ---- Affliction -----------------------------------------------------------------------------
build("265_affliction", 36, f"""
# Item 1385: Agony and Corruption (Wither 445474) refresh from their auras; Unstable Affliction spends
# Soul Shards on one target; Seed of Corruption only on 3+ targets; Shadow Bolt fills.
{rule("knows(980) and ready(980) and in_combat and target_aura_remaining(980) <= 5400", "cast 980")}
{rule("knows(172) and ready(172) and in_combat and target_aura_remaining(445474) <= 4000 and target_aura_remaining(146739) <= 4000", "cast 172")}
{rule("knows(1259790) and ready(1259790) and in_combat and affordable(1259790)", "cast 1259790")}
{DEF(48181)}
{DEF(442726)}
{DEF(205180)}
{DEF(1257052)}
{rule("knows(27243) and ready(27243) and in_combat and affordable(27243) and target_enemies_within(10) >= 3 and not own_aura_up(27243)", "cast 27243")}
{rule("knows(686) and ready(686) and in_combat", "cast 686")}
""")
