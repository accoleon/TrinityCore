# Item 475 - duplicate generic Skyriding trait configs

Root cause: Player::LoadFromDB runs _LoadSpells (Player.cpp ~19250) BEFORE _LoadTraits (Player.cpp:30294). A saved
passive Skyriding Basics (376777) casts its CREATE_TRAIT_TREE_CONFIG effect (spell 384557) during that window.
Spell::EffectCreateTraitTreeConfig (SpellEffects.cpp:6256) guards with `IsLoading() && TraitConfigs.empty()`, but for bots
IsLoading() was false (session PlayerLoading not set) and TraitConfigs is empty -> no existing config found ->
CreateTraitConfig makes a new generic config; _LoadTraits then also loads the saved one = 2 configs, saved on next save.
Slice log (before fix, boot B = first relog after the spell was saved):
  EffectCreateTraitTreeConfig Levelbot spell=384557 loading=false inWorld=false configs=0 existing=0
  CreateTraitConfig Levelbot id=1791910575 type=3 sys=1 var=0 loading=false inWorld=false configs=0
  _LoadTraits Levelbot configRows=4 ... (the saved generic 1791910518 loads after)
Exactly one extra config, not one per login: later boots find configs=5 existing!=0. Server-wide batches on live = the
first restart after the bots learned the spell (BotTravelMgr.cpp:2435 learns it at the first tick). Humans: same window
exists for any saved passive that casts this effect, so the core fix covers them.
Fix: Player::m_traitsLoadPending (true from LoadFromDB start, false at end of _LoadTraits); the effect returns while pending.
Migration: sql/updates/characters/master/2026_10_13_01_characters_dedupe_generic_trait_configs.sql (keeps lowest id per
guid/traitSystemId/variationId, deletes the removed configs' character_trait_entry rows).
Results on slice DB: before migration 3 bots x 2 configs, 18 entries; after boot (updater applied, row in `updates`) 3 x 1, 9 entries, 0 orphans.
Fix test: wiped type-3 configs + spell, 4 successive boots: count per guid 1,1,1,1.
Note: character_spell 376777 was 3 rows after boot A then 0 after boot B (spell not persisted across boots; bot relearns each boot) - untouched.
