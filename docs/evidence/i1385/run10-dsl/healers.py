#!/usr/bin/env python3
"""Item 1385 healer rotation edits from the pristine copy in the repo root."""
SRC = "/home/accoleon/wowmidnight/bot_rotations_dsl/native/"
DST = "/home/accoleon/wowmidnight/stacks/active/i1385j/dsl/bot_rotations_dsl/native/"

def load(n):
    return open(SRC + n + ".dsl").read().split("\n")

def save(n, lines):
    open(DST + n + ".dsl", "w").write("\n".join(lines))

def L(a, b, lines):
    return lines[a - 1:b]

# ---- Restoration shaman ---------------------------------------------------------------------
n = "264_restoration"
s = load(n)
assert s[25].startswith("when knows(61295)") and s[27].startswith("when knows(1064)") and s[35].startswith("when knows(382021)"), "264 layout"
new = L(1, 26, s)
new += ["# Item 1385: Healing Rain on the most hurt member with 3+ at 90 percent or less, Healing Stream Totem and Surging Totem on cooldown",
        "# once two members are hurt, Chain Heal from 3 members at 90 percent.",
        "when knows(73920) and ready(73920) and in_combat and self_mana_pct >= 20 and not is_moving and count(party_members, hp_pct <= 90) >= 3 -> cast_at 73920 at lowest_friend",
        "when knows(5394) and ready(5394) and in_combat and self_mana_pct >= 15 and count(party_members, hp_pct <= 95) >= 2 -> cast 5394 self",
        "when knows(444995) and ready(444995) and in_combat and self_mana_pct >= 15 and count(party_members, hp_pct <= 95) >= 2 -> cast 444995 self",
        "when knows(1064) and self_level >= 10 and ready(1064) and count(party_members, hp_pct <= 90) >= 3 and target_hp_pct <= 90 -> cast 1064 party_member"]
new += L(29, 35, s)
# Earthliving Weapon: the imbue is the enchant spell 382024 (the cast 382021 carries no enchant effect), as Flametongue's 334294.
new += ["when knows(382021) and self_level >= 10 and ready(382021) and in_combat and not weapon_imbued(382024) -> cast 382021"]
new += L(37, len(s), s)
save(n, new)

# ---- Discipline -----------------------------------------------------------------------------
n = "256_discipline"
s = load(n)
assert s[36].startswith("when knows(17) and ready(17) and has_aura(81749)"), "256 layout"
new = L(1, 37, s)
new += ["# Item 1385: Atonement first - Power Word: Radiance on the first member without it, then Power Word: Shield on members with",
        "# neither Atonement nor Weakened Soul (6788) - until a few members carry it; the damage rules below then heal through it.",
        "when knows(194509) and ready(194509) and in_combat and has_aura(81749) and self_mana_pct >= 30 and count(party_members, has_aura(194384)) < 6 -> cast 194509 first(party_members, not has_aura(194384))",
        "when knows(17) and ready(17) and in_combat and has_aura(81749) and self_mana_pct >= 25 and count(party_members, has_aura(194384)) < 10 -> cast 17 first(party_members, not has_aura(194384) and not has_aura(6788))"]
rest = L(38, len(s), s)
# the raid-wide gate: a damage rule waits only while 3 or more members are below 40 percent (an emergency)
rest = [r.replace("count(party_members, hp_pct < 70) == 0", "count(party_members, hp_pct < 40) <= 2") for r in rest]
new += rest
save(n, new)

# ---- Restoration druid ----------------------------------------------------------------------
n = "105_restoration"
s = load(n)
assert s[32].startswith("when knows(33763)") and s[34].startswith("when knows(774) and ready(774) and group_tank"), "105 layout"
new = L(1, 31, s)
new += [
 "# Item 1385: Lifebloom is refreshed on the tank only while it is hurt (a full-health refresh was 86 percent overheal).",
 "when knows(33763) and ready(33763) and group_tank and target_hp_pct <= 90 and target_aura_remaining(33763) <= 4500 -> cast 33763 group_tank",
 "# Rejuvenation on the tank only while it is hurt and mana lasts.",
 "when knows(774) and ready(774) and group_tank and target_hp_pct <= 90 and self_mana_pct >= 30 and target_aura_remaining(774) <= 3600 -> cast 774 group_tank",
 "# Wild Growth above every blanket Rejuvenation: 3+ members at 90 percent or less.",
 "when knows(48438) and ready(48438) and in_combat and self_mana_pct >= 20 and count(party_members, hp_pct <= 90) >= 3 and target_hp_pct <= 90 -> cast 48438 party_member",
 "# Tranquility when 8+ members are at 60 percent or less.",
 "when knows(740) and ready(740) and in_combat and count(party_members, hp_pct <= 60) >= 8 -> cast 740",
]
new += L(36, 37, s)[:1]  # the pre-Rejuvenation comment
new += ["when knows(774) and ready(774) and self_mana_pct >= 40 -> cast 774 first(party_members, incoming_pct(lead_absorb) >= 15 and not has_aura(774))"]
new += L(38, 39, s)
new += L(42, 43, s)
new += ["# Rejuvenation spread to hurt members, only while mana holds above 40 percent.",
        "when knows(774) and ready(774) and in_combat and self_mana_pct >= 40 -> cast 774 first(party_members, hp_pct <= 85 and not has_aura(774))"]
new += L(46, len(s), s)
save(n, new)

# ---- Preservation ---------------------------------------------------------------------------
n = "1468_preservation"
s = load(n)
assert s[40].startswith("# Essence Burst") and s[50].startswith("# Dream Breath") and s[62].startswith("# Echo on the most hurt"), "1468 layout"
new = L(1, 40, s) + L(51, 62, s) + L(41, 50, s) + L(63, len(s), s)
save(n, new)
