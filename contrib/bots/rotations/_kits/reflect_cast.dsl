# An enemy's single-target damage cast aimed at the warrior is left to finish (the party's kick orders skip it while Spell
# Reflection is ready) and turned back: the press comes in the cast's last second, the reflection holds 5 s.
# $1 spell.
when in_combat and knows($1) and ready($1) and not has_aura($1) and reflectable_cast_ms >= 0 and reflectable_cast_ms <= 1000 -> cast $1 self
