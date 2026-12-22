# A personal defensive at the start of periodic damage that nobody will dispel and that would leave a quarter of the health
# or less at its end (`aura_lowest_pct`), in a party (under 10 members). In combat or out of
# it: a bleed or a poison ticks on after the fight. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and (in_combat or aura_loss_pct(0) > 0) and group_members < 10 and not has_aura($1) and aura_lowest_pct <= 25 and not defensive_held -> cast $1 self
