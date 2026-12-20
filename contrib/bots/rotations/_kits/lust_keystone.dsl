# In a Mythic Keystone run the group's haste caster casts Bloodlust-class haste on the first large pull of trash, as the
# reference parties do at their first big pull. $1 spell, $2 victim max health.
when knows($1) and ready($1) and in_combat and keystone_running and lust_caster and victim and victim_max_hp >= $2 and not (has_aura(57724) or has_aura(57723) or has_aura(80354) or has_aura(390435) or has_aura(264689) or has_aura(95809)) -> cast $1
