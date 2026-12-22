# A spell of its own ends the root that holds the bot in an area strike. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when held_in_strike and knows($1) and ready($1) -> cast $1
