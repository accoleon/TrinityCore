# A group cooldown in a party (under 10 members) on the party's projected health loss: $2 percent of a member's maximum
# health within 6 s summed over the members (`party_incoming_pct`), outside a chained gather's draw, one per window. $1 spell.
# Out of a boss fight `group_cooldown_claimed` also holds until the damage has landed, and keeps the bot's next cooldown for later.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and in_combat and group_members < 10 and pull_gather != 1 and party_incoming_pct(6000) >= $2 and not group_cooldown_claimed -> cast $1
