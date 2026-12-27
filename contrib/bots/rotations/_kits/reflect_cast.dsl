# Spell Reflection for the spells the dungeon guide lists as reflectable (`reflect` lines): a cast aimed at the warrior, which the party leaves to
# finish while the reflection is ready, and a throw at members picked at random that more likely than not hits it. The press comes in the last
# half second before the cast ends, the reflection holds 5 s.
# $1 spell.
when in_combat and knows($1) and ready($1) and not has_aura($1) and reflectable(500) -> cast $1 self
