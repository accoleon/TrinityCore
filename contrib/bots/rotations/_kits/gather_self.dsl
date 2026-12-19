# A self spell for the first gather of a pull, nothing hostile near. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when first_gather and not in_combat and not is_moving and enemies_within(15) == 0 and knows($1) and ready($1) -> cast $1 self
