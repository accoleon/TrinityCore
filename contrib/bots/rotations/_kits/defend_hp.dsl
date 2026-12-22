# A personal defensive at a health floor. $1 spell, $2 level, $3 self health percent.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and self_level >= $2 and ready($1) and in_combat and self_hp_pct <= $3 and not defensive_held -> cast $1 self
