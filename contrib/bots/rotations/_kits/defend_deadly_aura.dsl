# A personal defensive on the bot's own deadly projection whose protection stands as another aura. $1 spell, $2 level, $3 aura.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and self_level >= $2 and ready($1) and in_combat and self_deadly and not has_aura($3) and not defensive_held -> cast $1 self
