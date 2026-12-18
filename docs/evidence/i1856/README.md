# Item 1856: the orange-red ring around party members

## Finding
The ring is Sun's Ember 1256237. Its SpellXSpellVisual 496285 -> SpellVisual 169314 has StateKit 243989, a kit that
plays for as long as the aura stays. 1256237 is the ember's own visual: DurationIndex 21 (no duration),
SPELL_ATTR5_NOT_ON_PLAYER, and wowhead lists it as "Aura is hidden". The player's buff from an ember is 1256271
(DurationIndex 3, 1 min, -20% damage taken, 20% heal, Fire procs through 1256315). Warcraft Wiki's Sun's Ember page
describes that buff. `npc_quel_danas_suns_ember` (quel_danas_intro.cpp) cast 1256237 on every player who stepped on
an ember during Light's Last Stand 86852. The aura has no duration and was saved with the character, so the Den of
Nalorakk party (Gunnar, Anders, Argyll; Lumenhald too in the slice DB) carried the ring everywhere.

## Ruled out (client stills plus `.wth` aura reads, same scene each time)
- Rune of Lingering 1287665 (fire variant 179316 through CasterPlayerCondition 154270 on 1279599): restaged without it, the ring stays.
- All Folio runes (`runes none`): the ring stays.
- Resilient Felblood Vial 274892 / 1295444: removed from the gear, the ring stays.
- The creatures: with every creature deleted and the bots out of combat, the ring stays.
- Bots 12 yd apart: one ring on Gunnar and one on Anders, none on Tankard. Of the auras Gunnar and Anders share
  and Tankard does not (`.list auras`), only 1256237 has a visual with a state kit.

## Fix
- The ember gives 1256271 instead of 1256237.
- Imperatus counts a player as empowered if they wear 1256271 or have the quest's 465382 objective done.
- A player script removes 1256237 from any player at login and on every map change.

## Files
Stage files `ring-*.stage` (one per toggle), checks `vial-off.check`, `ember.check`, `ember-addon.check`,
`after.check`. Stills and aura lists: `RAW-WINDOWS.md`.

## Open
After the fix, Gunnar alone still shows a small fiery orb, about a quarter of the ring's size. His only auras with a
state-kit visual are seven Kael'thas weapon spells (1226216 Infinity Blades, 1226232, 1226304, 1226316, 1226342,
1226351, 1226491). Anders does not carry them. Not investigated.
