# The dispel the controller's order names. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when assigned_dispel_spell == $1 and ready($1) -> cast $1 assigned_dispel_target
