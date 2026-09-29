--
-- Player bots (local): the frost mage Glacial Spike row
-- (roadmap item 2, stage C - "the Icicles slice ... with its compiler entry and
-- one condition row").
--
-- The button is `199786` Glacial Spike, and it is gated on the state the icicle
-- chain ends in: `1222865`, the transform aura that the Icicles passive
-- (1246832 -> 205473 x5) applies at five stacks and that Glacial Spike's own
-- script removes again when it is spent. This is the whole reason the row exists
-- - in this build the client's frost Single Button Assistant list (root 85)
-- ships no 199786 at all, so the step is inserted by the compiler
-- (`CLASSDEX_EXTRA_STEPS[64] = [(199786, 116)]`, in front of the Frostbolt
-- button it upgrades) and, without a gate, that step would fire on every GCD -
-- a button with no cooldown, ahead of the fillers it must not replace.
--
-- Gate on 1222865 and *not* on "205473 at 5 stacks": the chain consumes 205473
-- as the transform takes over (the model the row's own `1246832 -> 205473 x5 ->
-- 1222865` names, and what the client's action-bar override expects), so a
-- stack-count gate would be permanently closed - the exact failure the roadmap
-- item calls "a row that exists but is placed too late looks exactly like a row
-- that does not fire". The stack count is what the aura script logs; the
-- transform is what the ladder can see.
--
-- `target_type = 1` (the current victim, like the spec's other damage rows) and
-- `in_combat = 1`; everything else is the default. `strategy = 'native'` is the
-- compiled ladder's strategy (roadmap item 221) and part of the condition
-- table's primary key, so the DELETE names it explicitly.
--
-- Delivered as a branch migration (the tree's `sql/updates/characters/master`,
-- which the worldserver auto-updater applies at boot) rather than through
-- `sql/custom/characters`, exactly like stage A's `..._92_..._elemental_voltaic_blaze.sql`;
-- the id rule is the same - strictly newer than the newest applied characters
-- migration (92 is that file).
--
DELETE FROM `bot_rotation_condition`
  WHERE `strategy` = 'native' AND `spec_id` = 64 AND `spell_id` = 199786;
INSERT INTO `bot_rotation_condition`
  (`strategy`, `spec_id`, `spell_id`, `target_type`, `min_targets`, `max_targets`,
   `self_aura`, `self_aura_stacks`, `self_aura_remaining_max_ms`, `self_aura_missing`,
   `target_aura`, `target_aura_stacks`, `target_aura_remaining_max_ms`, `target_aura_missing`,
   `target_hp_max`, `target_hp_min`, `self_hp_max`, `self_hp_min`,
   `min_power`, `max_power`, `target_casting`, `in_combat`) VALUES
  -- "Spend the five Icicles": the transform is up exactly while the chain holds
  -- them, and casting the spike takes it down again.
  ('native', 64, 199786, 1, 0, 255, 1222865, 0, 0, 0, 0, 0, 0, 0, 100, 0, 100, 0, 0, 0, 0, 1);
