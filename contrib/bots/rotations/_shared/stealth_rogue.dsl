# Stealth 1784 between the fights of an instance, spliced into every Rogue spec row after its poisons. A rogue cannot enter it in combat, so it
# goes up as soon as the last fight ends and again after everything that ended it: a use of an object, a harmful hit, a dismount. It has no global
# cooldown and does not slow the rogue. Food, drink and Recuperate are finished first.
when knows(1784) and ready(1784) and is_in_instance and not in_combat and not has_aura(1784) and not has_aura(11327) and not movement_is_mounted and not resting and not eating and not drinking and not has_aura(1231418) -> cast 1784 self
