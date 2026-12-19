# The tank's taunt on a loose victim.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when in_combat and role == tank and target_loose and ready(taunt) -> cast taunt victim
