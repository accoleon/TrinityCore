# The interrupt on a casting victim. $1 spell, $2 level.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and self_level >= $2 and ready($1) and victim and in_combat and interruptible_caster -> cast $1 victim
