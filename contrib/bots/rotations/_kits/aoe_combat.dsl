# An area spell when enough enemies are inside a radius. $1 spell, $2 radius, $3 count.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when in_combat and knows($1) and enemies_within($2) >= $3 and ready($1) -> cast $1
