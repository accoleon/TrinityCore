# A permanent self-buff or stance on its own spell: known, level-gated, in combat, no own aura, imbue, poison, pending heal or damage-over-time of it up. $1 spell, $2 level.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and self_level >= $2 and ready($1) and in_combat and not own_aura_up($1) and not weapon_imbued($1) and not poison_class_up($1) and not heal_not_needed($1) and not dot_still_running($1) -> cast $1
