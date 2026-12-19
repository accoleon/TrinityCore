# A group cooldown when enough members are projected deadly, one per window. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and deadly_count >= group_cooldown_members and not group_cooldown_claimed -> cast $1
