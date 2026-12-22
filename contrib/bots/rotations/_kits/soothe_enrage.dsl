# An enrage taken off the enemy the party's plan gives this bot's spell (`enrage_target`): the removals are shared out among the members, and one
# waits while deaths near the enraged enemy are about to add stacks. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when in_combat and knows($1) and ready($1) and affordable($1) and enrage_target($1) -> cast $1 enrage_target($1)
