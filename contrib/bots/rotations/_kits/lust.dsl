# The group's haste caster casts Bloodlust-class haste. $1 spell, $2 victim max health.
# Positional arguments `$1`..`$n` are the include line's words; the rule below is spliced in without this comment.
when knows($1) and ready($1) and in_combat and lust_caster and not boss_reserve($1) and victim and victim_max_hp >= $2 and not (has_aura(57724) or has_aura(57723) or has_aura(80354) or has_aura(390435) or has_aura(264689) or has_aura(95809)) -> cast $1
