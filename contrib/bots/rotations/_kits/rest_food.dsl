# Conjure food or drink while resting with none carried. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when not in_combat and not is_moving and resting and enemies_within(15) == 0 and (carries(food) == 0 or carries(drink) == 0) and knows($1) and ready($1) -> cast $1 self
