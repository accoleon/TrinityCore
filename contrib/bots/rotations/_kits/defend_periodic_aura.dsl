# `defend_periodic` for a defensive whose protection stands as another aura. $1 spell, $2 aura.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and (in_combat or aura_loss_pct(0) > 0) and group_members < 10 and not has_aura($2) and aura_lowest_pct <= 25 and not defensive_held -> cast $1 self
