# `soothe_enrage` for a healer: its global cooldown goes to an enrage only while no member is endangered. $1 spell,
# $2 the talent the dispel needs (the spell itself when it needs none).
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when in_combat and knows($1) and knows($2) and not any(party_members, alive and distance <= 40 and (projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))) and ready($1) and affordable($1) and enrage_target($1) -> cast $1 enrage_target($1)
