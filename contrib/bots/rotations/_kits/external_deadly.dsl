# An external on the first member a boss ability makes deadly. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) -> cast $1 first(party_members, deadly and deadly_by_ability and not external_claimed)
