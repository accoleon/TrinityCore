# The tank's peel taunt on an untaunted enemy.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when in_combat and role == tank and untaunted_enemy and ready(taunt) -> cast taunt untaunted
