# A personal defensive for a hit a boss script has already aimed at the bot (a mark it carries), in a party: as it is about to land, when it
# takes $3 percent of the bot's health or more. One kept for a later damage window still answers a hit that would kill.
# $1 spell, $2 the aura its protection stands as, $3 percent.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and in_combat and group_members < 10 and not has_aura($2) and marked_hit_pct(1500) >= $3 and (not defensive_held or marked_hit_pct(1500) >= self_hp_pct) -> cast $1 self
