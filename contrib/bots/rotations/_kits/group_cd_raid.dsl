# A raid cooldown on the raid damage window or on a hurt raid. $1 spell, $2 hp percent, $3 member count.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and in_combat and group_members >= 10 and (raid_cooldown_window or count(party_members, hp_pct <= $2) >= $3) and not group_cooldown_claimed -> cast $1
