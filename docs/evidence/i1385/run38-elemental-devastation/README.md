# Elemental and Devastation: missing mechanics, rotations, 12.1 class set bonuses (slice slice-i1385-r38)

- `dummy-*.stage`: one level 90 bot per spec at the Raider's Training Dummy (spawn 850249), wing1-bf.stage gear, default
  builds. The `*-return.stage` files re-place an Elemental bot that walked off on a questing route before its `goal none`
  applied (roadmap item 1671).
- `dummy-before.txt` (Argyllcd, Kozalcb: bots-branch binary and rotations), `dummy-after.txt` (Kozalcc),
  `dummy-elemental-after.txt` (Argyllce: Ascendance, Ancestral Swiftness charge, set bonuses, first rotation),
  `dummy-elemental-after2.txt` (Argyllcf: + Master of the Elements), all `dummy_mix_summons.py` over 180 s;
  `dummy-casts.txt` the casts per spell in each window.
- `dsl/native/`: the two changed rotations, compiled alone into
  `sql/updates/characters/master/2026_12_09_15_characters_bot_rotation_elemental_devastation.sql`.
- `wing1-cr.stage` -> `pull-encounter-1.txt|json`: organic wing 1 raid finder (3316) run, Nek'zali kill 5:39,
  `tools/telemetry/telemetry slice-i1385-r38 encounter 1 --wcl`; `casting-loss-encounter-1.txt`
  (`../run31-caster-rotations/casting_loss.py`).
- `set-bonus-dmgmods.txt` (`.bots dmgmods`: the set auras each bot carries and the modifiers that hit each spell),
  `set-bonus-procs.txt` (`Combat proc set_bonus` events per bot), `set-bonus.check` / `set-bonus-check.txt`.
