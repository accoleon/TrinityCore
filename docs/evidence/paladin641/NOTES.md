# item 641 - Shake the Heavens 431533 (Templar)

## Fix
- `sql/updates/world/master/2026_11_08_03_world_pal_shake_the_heavens.sql`: `spell_proc` 431533 limited to Hammer of
  Light (SpellFamilyName 10, SpellFamilyMask0 0x20000000, SpellTypeMask 0x7, SpellPhaseMask 0x1); `spell_script_names`
  431533 `spell_pal_shake_the_heavens`, 431536 `spell_pal_shake_the_heavens_periodic`. Applied by the updater
  (`updates` row `2026_11_08_03_world_pal_shake_the_heavens.sql RELEASED`).
- `spell_paladin.cpp`: 431533 OnEffectProc -> 431536 on the paladin; 431536 OnEffectPeriodic -> 431398 on the current
  target (alive + IsValidAttackTarget), else the closest live enemy in combat with the paladin within 30 yd in LOS, else
  nothing. DEBUG lines on `spells.paladin`: `431533 proc`, `431536 tick ... pick target|closest|none`, `431398 cast ... result N`.

## Slice run (console only, vplan 641 rehearsed)
- Bot Shaketest (guid 45), level 90, spec 66: `character_trait_entry` has 117823 (Shake the Heavens) and 117813
  (Light's Guidance). `.bots aura Shaketest 431533` -> `present stacks 1 remaining -1ms`.
- `.bots summon Shaketest 36 100 0.1` (vplan step 8) despawns the golem at once: the hpPct argument is the bot's
  health floor (`summon despawned: hp 73%, reason hp`). Use `36 10 0.1`.
- Staged mode does not hold the bot at the teleport: between fights it flies back to its guide (map 0).
- Native Prot rotation and the `templar662` fixture both cast Divine Toll (375576) but never Hammer of Light:
  `BotRotationMgr.cpp:6333` gates on `SpellHistory::IsReady(375576)` (60 s cooldown) before the override is resolved
  at `:6405`, and the ready aura 1246643 lasts 20 s (DurationIndex 18). Read while it was up:
  `aura 1246643 Hammer of Light: present stacks 1 remaining 5542ms` with
  `rotation spell 375576 not cast: gate 'ready' refused it (... the spell's own cooldown is running)`.
  The one resolution seen (`Shaketest cast 375576 -> 427453`, right after login) failed with SPELL_FAILED_NO_POWER (0 Holy Power).
  Ret is no way around it: Wake of Ashes ChargeCategory 2285 has MaxCharges 1, recovery 30 s > 20 s.

## Check (`shake641.check`, --since-boot): 6 PASS, 4 FAIL
PASS: proc/script rows, migration applied, 0 `Spell 431533/431536 [EffectIndex: 0] does not have triggered spell`
(the nospell logger is live: 11011 such lines for other spells), 0 procs off a non-Hammer-of-Light spell while the
bot cast Judgment 275779, Shield of the Righteous 53600, Avenger's Shield 31935, Divine Toll (17 verified casts, 3 Divine Toll).
FAIL: no Hammer of Light cast, so no 427453 proc, no 431536 tick, no 431398 cast.
