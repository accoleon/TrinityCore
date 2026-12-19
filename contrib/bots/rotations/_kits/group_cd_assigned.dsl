# The raid cooldown the instance controller's order names. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when assigned_group_cooldown_spell == $1 and ready($1) and not group_cooldown_claimed -> cast $1
