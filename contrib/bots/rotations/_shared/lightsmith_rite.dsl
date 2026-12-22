# A Lightsmith's weapon rite, in and out of combat: the hour-long imbue ends with the weapon's temporary enchant (a swap, its end).
# Rite of Sanctification 433568 (primary stat and armor) or Rite of Adjuration 433583 (Stamina), whichever the talents hold.
when knows(433568) and ready(433568) and not weapon_imbued(433568) -> cast 433568 self
when knows(433583) and ready(433583) and not weapon_imbued(433583) -> cast 433583 self
