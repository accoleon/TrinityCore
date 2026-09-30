--
-- Player bots (local): the holy paladin healer ladder (roadmap item 228, r16).
--
-- Roadmap item 207's symptom was a holy paladin seated as the party's healer
-- casting nothing at the party for a whole run (two runs, 46 and 37 deaths) while
-- its *only* rotation output was aimed at itself (`Bot 'Hadrian' rotation cast
-- spell 20473 on 'Hadrian'`). r16 corrected the premise: the ladder and its
-- `target_type = 3` rows exist and heal wherever they are loaded (the live table
-- heals 32 times in one run), and the failing runs had loaded a **stale
-- `characters` clone**. `BotRotationMgr::Load` now warns when a spec
-- `GetRoleSpec` can seat as the party's healer carries no heal rung, and this
-- file is the ladder rows r16 asked for on top of the re-import:
--
--   * `min_power = 3` on Word of Glory (85673) - the row's own comment claimed
--     "there is no Holy Power column to gate it"; the column exists
--     (`bot_rotation_condition.min_power`, read by `BotRotationMgr::UpdateBot`)
--     and Word of Glory is *the* Holy Power spender, so a bot with less than 3
--     Holy Power should not spend its GCD on a cast the core will refuse.
--   * a **Beacon of Light** (53563) upkeep rung - the transfer buff, on the
--     party member that most needs it (`target_type = 3`: the tank first, else
--     the lowest health), skipped for a member who already carries it
--     (`target_aura_missing = 53563`). Its unlock level is 16
--     (`SpellLevels.db2`), so that is its `min_level`.
--     Caveat, stated rather than hidden: the picker can only *prefer* the tank,
--     not require it, so with the party at full health the beacon lands on
--     whoever is below `target_hp_max = 100` and moves when the tank tops up. It
--     is one GCD on a spell with no cooldown, placed *below* every heal, so it
--     can never preempt a heal. **Measured live (item-228 slice, Stockade, five
--     bots, ~2 min window): 34 of 63 heal-decision lines were 53563 re-casts** -
--     the beacon moved off the tank onto the lowest-health member every time the
--     tank already carried it, because `target_aura_missing` skips the holder and
--     the picker has no "tank only" kind. The row is kept (the transfer buff is
--     worth one GCD between heals), and the picker gap is named as item 96/207's
--     residual: a band-free target kind, or a target kind that requires the
--     party's tank.
--   * the **cooldown rungs**: Tyr's Deliverance (200652), Divine Toll (375576)
--     and Avenging Crusader (216331 - this build's Avenging Wrath-family holy
--     cooldown, already a compiled step, moved up the ladder here), each gated
--     on `in_combat` and paced by its own cooldown, exactly like the tank
--     ladder's `Avatar`/`Ravager` rows. Without a move up the ladder they would
--     never fire: a priority list walks top-down and always finds a heal below
--     them that is castable.
--
-- Ids verified against this build (`dev-tools/wowdb2`): 53563 Beacon of Light
-- (holy paladin's own spec kit, `SpecializationSpells` SpecID 65 DisplayOrder 0;
-- unlock level 16 in `SpellLevels.db2`), 200652 Tyr's Deliverance, 375576 Divine
-- Toll (the id the compiled SBA ladders for Protection/Retribution already
-- carry; the other `Divine Toll` id, 304971, is not in any compiled list),
-- 216331 Avenging Crusader, 85673 Word of Glory.
--
-- **This is a stopgap and the compiler is the real home.** `bot_rotation` rows
-- are emitted from `tools/rotation-compiler/compile_rotations.py` via its
-- `HEALER_STEPS` map, so a full re-import of `build/rotation/rotations.sql`
-- rewrites spec 65's `native` rows and drops the three new steps unless the
-- compiler is taught them (add 200652 and 375576 to `HEALER_STEPS[65]` and move
-- 216331 with them; the exact diff is in the item-228 slice report). The rows
-- here are what makes the *behaviour* correct on a stack whose data predates
-- that change, which is the same shape as
-- `local_sql_fixes/characters/2026_09_29_80_characters_bot_guide_step_kill_ids.sql`.
--
-- Idempotent: spec 65's `native` ladder and its condition rows are deleted and
-- re-inserted whole, the shape `2026_09_25_00_characters_bot_rotation.sql`'s own
-- healer file uses. Scoped to `strategy = 'native'`, so the hand-authored
-- `voidspark` ladder cannot be touched.
--

-- --- the ladder: heals first, cooldowns in front of them, upkeep behind ------
--
-- `min_level` is the compiler's convention: the real SkillLineAbility /
-- SpellLevels unlock level for an auto-learned ability, the specialization
-- unlock level (10) for a spec/talent one.
DELETE FROM `bot_rotation` WHERE `strategy` = 'native' AND `spec_id` = 65;
INSERT INTO `bot_rotation` (`strategy`, `spec_id`, `step_index`, `spell_id`, `min_level`) VALUES
  ('native', 65,  0,  96231, 27),  -- Rebuke             (interrupt, the class utility row)
  ('native', 65,  1,    498, 26),  -- Divine Protection  (the class defensive)
  ('native', 65,  2,    633, 14),  -- Lay on Hands      (emergency, <= 25 % and in combat)
  -- the cooldowns, before the fillers so they are not starved by them
  ('native', 65,  3, 200652, 10),  -- Tyr's Deliverance  [NEW]
  ('native', 65,  4, 375576, 10),  -- Divine Toll        [NEW]
  ('native', 65,  5, 216331, 10),  -- Avenging Crusader  (moved up from step 10)
  -- the heal ladder itself (unchanged ids and order; 85673 gains min_power = 3)
  ('native', 65,  6,  20473, 10),  -- Holy Shock
  ('native', 65,  7,  85673,  7),  -- Word of Glory      (>= 3 Holy Power)
  ('native', 65,  8,  19750, 10),  -- Flash of Light
  ('native', 65,  9,  82326, 11),  -- Holy Light
  -- the upkeep buff, below every heal (it can never preempt one)
  ('native', 65, 10,  53563, 16),  -- Beacon of Light    [NEW]
  -- what the compiled SBA list already carried behind the heals
  ('native', 65, 11,  26573, 10),  -- Consecration
  ('native', 65, 12, 275773, 10),  -- Judgment
  ('native', 65, 13,  24275, 10);  -- Hammer of Wrath

-- --- the gates --------------------------------------------------------------
--
-- Column order matches `bot_rotation_condition`'s schema (see
-- `2026_09_29_90_characters_bot_rotation_strategy.sql`, which carries the
-- `strategy`/`min_range`/`pile_*` columns this list includes).
--   target_type  1 = the victim, 2 = self, 3 = the party member that most needs
--                    it (tank first, else lowest health)
--   target_hp_max  the band the row is offered on
--   in_combat    0 = any time (a party is topped up between pulls too)
DELETE FROM `bot_rotation_condition`
  WHERE `strategy` = 'native' AND `spec_id` = 65
    AND `spell_id` IN (633, 20473, 85673, 19750, 82326, 53563, 200652, 375576, 216331);
INSERT INTO `bot_rotation_condition`
  (`strategy`, `spec_id`, `spell_id`, `target_type`, `min_targets`, `max_targets`,
   `self_aura`, `self_aura_missing`, `target_aura`, `target_aura_missing`,
   `target_hp_max`, `target_hp_min`, `self_hp_max`, `self_hp_min`,
   `min_power`, `max_power`, `target_casting`, `in_combat`, `min_range`,
   `pile_targets`, `self_hp_max_pile`) VALUES
  -- Lay on Hands: the 10-minute emergency, on the tightest band and in combat.
  ('native',  65,   633, 3, 0, 255, 0, 0, 0,     0,  25, 0, 100, 0,  0, 0, 0, 1, 0, 0, 0),
  -- Tyr's Deliverance: the healing cooldown, on the caster; not while its own
  -- buff is running (a 12 s heal window), and only in a fight.
  ('native',  65, 200652, 2, 0, 255, 0, 200652, 0, 0, 100, 0, 100, 0,  0, 0, 0, 1, 0, 0, 0),
  -- Divine Toll: cast at the fight's victim (the id the compiled Protection and
  -- Retribution ladders already use), in combat, paced by its own cooldown.
  ('native',  65, 375576, 1, 0, 255, 0, 0, 0,     0, 100, 0, 100, 0,  0, 0, 0, 1, 0, 0, 0),
  -- Avenging Crusader: the Avenging-Wrath-family cooldown, on the caster, not
  -- stacked on itself, in combat.
  ('native',  65, 216331, 2, 0, 255, 0, 216331, 0, 0, 100, 0, 100, 0,  0, 0, 0, 1, 0, 0, 0),
  -- Holy Shock: the signature instant spot heal, widest band of the ladder.
  ('native',  65,  20473, 3, 0, 255, 0, 0, 0,     0,  85, 0, 100, 0,  0, 0, 0, 0, 0, 0, 0),
  -- Word of Glory: the instant Holy Power spender, and the reason this file
  -- exists - `min_power = 3` (the column is read and enforced; the old comment
  -- claiming it does not exist is stale).
  ('native',  65,  85673, 3, 0, 255, 0, 0, 0,     0,  60, 0, 100, 0,  3, 0, 0, 0, 0, 0, 0),
  -- Flash of Light: the fast cast-time filler.
  ('native',  65,  19750, 3, 0, 255, 0, 0, 0,     0,  70, 0, 100, 0,  0, 0, 0, 0, 0, 0, 0),
  -- Holy Light: the slow, efficient filler, behind Flash of Light.
  ('native',  65,  82326, 3, 0, 255, 0, 0, 0,     0,  50, 0, 100, 0,  0, 0, 0, 0, 0, 0, 0),
  -- Beacon of Light: the upkeep buff. `target_hp_max = 100` is the row's "no
  -- band" (a member at full health is the only one skipped), `target_aura_missing`
  -- is the "already beamed" half, and `in_combat = 0` keeps it up between pulls.
  ('native',  65,  53563, 3, 0, 255, 0, 0, 0, 53563, 100, 0, 100, 0,  0, 0, 0, 0, 0, 0, 0);
