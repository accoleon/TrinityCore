# `soothe_enrage` for a dispel that a talent gives the spell. $1 spell, $2 the talent.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when in_combat and knows($1) and knows($2) and ready($1) and affordable($1) and enrage_target($1) -> cast $1 enrage_target($1)
