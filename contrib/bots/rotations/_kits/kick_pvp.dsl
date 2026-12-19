# The interrupt on the kick target in a battleground or arena. $1 spell, $2 range.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when in_combat and knows($1) and ready($1) and kick_target(in_battleground or in_arena, $2) -> cast $1 kick_target(in_battleground or in_arena, $2)
