# The controller's dispel order ahead of the heals: an aura whose ticks still take $2 percent or more of its bearer's maximum
# health, unless a member is about to die that a heal can still reach. $1 spell, $2 percent.
when assigned_dispel_spell == $1 and ready($1) and assigned_dispel_loss_pct >= $2 and not any(party_members, alive and distance <= 40 and hp_pct <= 25 and projected_hp_pct <= 0) -> cast $1 assigned_dispel_target
