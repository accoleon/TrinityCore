# buff without the level gate. $1 spell.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and in_combat and not own_aura_up($1) and not weapon_imbued($1) and not poison_class_up($1) and not heal_not_needed($1) and not dot_still_running($1) -> cast $1
