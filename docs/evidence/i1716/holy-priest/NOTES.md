Holy Priest (item 1716), slice i1716pr. Reference: Priest-Holy 1 of YrXcwT3CxzbGtPQg#1 (raw 253.1 k/s, effective 88.6 k/s).

Waves (rosters from ../remeasure7): wave1.stage = p, q, p-u, q-v (encounters 4, 2, 3, 1) on build 2fe5912870 (before the
Divine Hymn fix: its raw is inflated, not counted for acceptance); parked with park-wave1.stage; wave2.stage = p-w, q-x
(encounters 5, 6) on build 531edf37d5. Per-ability tables: wave1-priest.txt, wave2-priest.txt (priest.py). Kills: kills.check(.out).

Talent audit of the staged build (talents-decode.py decodes the stage file's talent string; hero tree Oracle):
- scripted before: Serendipity/Holy Words 63733 (+Benediction 1262763 and Prayer of Healing under Ultimate Serenity now),
  Piety 1246802/443126, Divine Service 391233, Light's Resurgence 193157, Lasting Words 471504, Voice of Harmony 390994,
  Dispersing Light 1215265, Binding Heals 368275, Protective Light 193063, Surge of Light 109186, Twist of Fate 390972,
  Assured Safety 440766, Power Infusion, Guardian Spirit, Angelic Bulwark, Leap of Faith, Angelic Feather, Translucent Image.
- data-only (spell modifiers, charges, stats): Miracle Worker, Prismatic Echoes effect 1, Seraphic Crescendo, Prayers of the
  Virtuous (+2 jumps, +4 max stacks), Uplifting Words, Angelic Touch effect 0, Healing Focus, Afterlife, Renewed Faith,
  Spiritual Guidance, Phantom Reach, Benevolence, Improved Fade, Strength of Resolve, Twin Disciplines, Unwavering Will,
  Move with Grace, Lightburst, Preemptive Care, Foreseen Circumstances, Preventive Measures, Holy Celerity, Light in the
  Darkness, Cosmic Wave, Waste No Time, Enlightenment.
- missing, implemented here: Mastery: Echo of Light 77485/77489 (+Prismatic Echoes effect 0), Twinsight 440742,
  Benediction 1262760 (1262766 grant from Serenity, from Prayer of Mending heals at a fitted 10%; 1262763 spends a stack and
  emits Cosmic Ripple), Ultimate Serenity heal 1250581 (+Lasting Words Renew on its targets), Cosmic Ripple 238136/243241.
- missing, not implemented: Benediction effect 0 (Divine Hymn pulses emit Cosmic Ripple at 75%; the reference cast no
  Divine Hymn), Restitution, Everlasting Light 1249233, Inspiration 390676 trigger, Apotheosis effect details.
- not scripted and errored at boot (pre-existing): spell_pri_eternal_sanctity effect mismatch on 1215245,
  spell_pri_guardian_spirit EFFECT_1 aura mismatch on 47788.

Shared fixes: Divine Hymn 64844 gets the "Healing reduced beyond $64843s5 targets" square-root cap (SpellMgr target caps);
MajorPlayerHealingCooldownHelpers::GetBonusMultiplier's condition (!IsRaid() || !IsBattleground(), always true) is now
!IsRaid() || IsBattlegroundOrArena(), so Divine Hymn +100%, Healing Tide Totem +100%, Tranquility/Revival +5% no longer
apply inside raids.

Open: Prayer of Mending raw per heal is about a third of the reference (ours 14-18 k/s raw over 156-206 heals; reference
41.7 k/s over 176 heal events), Renew raw 27-34 vs 51.6 k/s, Smite 17-20 casts per minute vs 4.2.
