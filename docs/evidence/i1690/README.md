# Encounter tactics as generic verbs; Nek'zali's walking-add control moved out of the rotations

Slice `slice-i1690`, based on `bots` 38487ec28a (run 49's tip, before run 48's hazard fix). Rosters: run 49's
`wing1-mw.stage` (Hero track, Unholy death knight seat) under fresh suffixes. `stage-library check`: the one `role`
finding every finder roster has.

## Change
- `BotEncounter::Policy::Tactics`: rules of a verb (`slow`, `root`, `stun`, `knockback`, `grip`), a target selector
  (`WalkingAdd`: the bot's victim when it is a walking spread add, else the walking add within the ability's reach first
  expected at the boss's home; `WalkingAddGrip`: `WalkingAddGripTarget`, moved unchanged from the rotation gate), the
  roles asked, conditions (`TACTIC_IF_NOT_SLOWED`) and a per-bot gap (`BotGapMs`).
- Ability lists: compiled in `BotEncounter.cpp` (class, spell, optional specs; list order is the order tried). A listed
  spell is checked at load against its spell data (mechanic, aura type, knockback or pull effect, triggered spells two
  levels deep) and dropped with an error if the data does not back it; Death Grip, Storm Bolt and Intimidation are
  `Scripted` (their effect is a script's). Server.log: `>> Loaded 24 of 24 bot tactic abilities`.
- `BotRotationMgr::RunEncounterTactics`, before `RunDslRotation`: for each rule asking for the bot's role and not in
  its gap, the first known, ready ability with a target that needs the verb (not stunned; slow: not slowed or rooted;
  root: not rooted; stun: stun diminishing level 1; no unexpired per-add claim of the verb) is cast through a one-rule
  program `when knows(X) and ready(X) and affordable(X) -> cast X tactic_target` (or `self` for an area round the
  caster), so every gate of the rotation's cast path applies. Events: `Combat.rotation.cast` `what=tactic` with
  `tactic`, `spell`, `target_guid`, `target_home_yd`; `Combat.rotation.tactic_kit` once per bot and boss.
- Nek'zali: grip (tank and damage dealers), stun, slow (one per bot per 8 s), root only on an unslowed add (one per bot
  per 12 s).
- Rotations (`dsl/native/`, migration `2026_12_09_22_characters_bot_rotation_walking_add_control_to_tactics.sql`): the
  walking-add rules leave 15 native rotations (62, 64, 70, 71, 72, 102, 250, 251, 252, 253, 254, 255, 262, 265, 269).
  The gates `victim_walking_add`, `victim_slowed`, `victim_stun_dr`, `walking_add_grip_target` stay in C++ (unused by
  the native rotations). `dsl_vocab.patch` adds the pointer gate `tactic_target`.
- Not a tactic class: interrupts. Their target (`kick_target`), assignment and claims are already shared over specs.
- Adopted from mod-playerbots: one shared selector per verb that skips a rooted unit, and per-class actions on that one
  shared trigger (`Ai/Base/Value/SnareTargetValue.cpp`, `Ai/Base/Trigger/GenericTriggers.cpp:651`
  `SnareTargetTrigger`). The 12.0.7 pbot bots (`wow-midnight-server/bots/src/`) have no crowd control.

## Pulls
| pull | encounter | roster | code | kill | Amani at the well | tactic casts (stun / slow / root / grip) |
|---|---|---|---|---|---|---|
| run 49 pull 2 | - | `mw` | rotation rules | 285.1 s | 0 | (rotation) Storm Bolt 2, Roots 7, Curse 7 |
| 1 | 1 | `tq` fresh | 4565be58fc (no gap, root before slow) | 324.9 s | 0 | 18 / 42 / 87 / 0 |
| 2 | 2 | `tq` re-pull after a restart | 0b8b28fca8 | interrupted 25 s (stack stopped) | - | - |
| 3 | 3 | `tq` re-pull after a restart (leftover state, not organic) | 0b8b28fca8 | 280.1 s | 0 | 18 / 22 / 13 / 0 |
| 4 | 4 | `ts` fresh, organic | 0b8b28fca8 | 344.5 s | 0 | 28 / 27 / 10 / 0 |
| 5 | 5 | `tu` fresh, organic | 0b8b28fca8 | 246.2 s | 0 | 14 / 19 / 14 / 0 |

- Pull 1: the two Balance druids cast Entangling Roots 80 times (their damage fell from 63144 / 61283 to 46372 / 43511);
  the per-bot gap and the not-slowed root condition were added for the later pulls.
- Encounters 2 and 3 are pull 1's `tq` group re-entering Nek'zali after a restart (the raid finder instance is not
  saved). The `tr` roster staged for pull 2 never queued (`tq` held the wing's one raid finder slot); it was set to goal
  none (`tr-retire.stage`) and `Bot.Raid.PartiesPerWing` raised to 2, then 3, so the fresh `ts` and `tu` rosters
  formed their own groups. Encounters 3 and 4 ran at the same time on the same server.
- Stage lengths (Stage One / Intermission / Stage Two): pull 4 82.0 / 147.2 / 115.3 s, pull 5 76.5 / 81.0 / 88.7 s,
  run 49 pull 2 78.3 / 100.1 / 106.7 s. Pull 4's long Intermission ran while encounter 3 was fought on the same server;
  pull 4 cast 65 tactics, pull 5 47. Pull 4's low
  damage is spread over specs that cast few or no tactics (Arcane 44168 dps with 2 Frost Nova casts, run 49 98199), so
  the tactic casts do not explain it; the two clean pulls (344.5 s, 246.2 s) bracket run 49's 285.1 s.
- Pull 5 per spell: Curse of Exhaustion 18, Entangling Roots 13, Storm Bolt 5, Hammer of Justice 4, Intimidation 3,
  Leg Sweep 2, Frost Nova 1, Wing Clip 1; Chains of Ice, Hamstring, Death Grip and the Arcane mage's Frost Nova 0.

## Per spec (pull 4, `tactic_kit` events and `tactic-counts-4.txt`)
| spec | known for the rules | cast |
|---|---|---|
| Arcane, Frost mage | root Frost Nova | Frost Nova 2, 2 |
| Retribution x2 | stun Hammer of Justice | 5, 4 |
| Arms, Fury | stun Storm Bolt, slow Hamstring | Storm Bolt 5, 6; Hamstring 0 |
| Balance x2 | root Entangling Roots | 3, 3 |
| Unholy | grip Death Grip, slow Chains of Ice | Chains of Ice 7; Death Grip 0 |
| Beast Mastery | stun Intimidation | 5 |
| Survival | slow Wing Clip | 0 |
| Affliction x2 | slow Curse of Exhaustion | 10, 10 |
| Windwalker | stun Leg Sweep | 3 |
| Marksmanship, Elemental, Outlaw, Devastation | nothing in the lists | - |
| Protection warrior, Vengeance (tanks) | grip: none | - |

- Not known in the default talent builds (`tactic_kit`): Concussive Shot (BM, MM, SV), Frost Shock (Elemental), Slow
  (Arcane), Disable (Windwalker), Hand of Hindrance (Retribution), Piercing Howl (Arms, Fury), Mighty Bash and Mass
  Entanglement (Balance), Asphyxiate (Unholy). This is run 49's open question: these rules never fired because the
  bots do not know the spells.
- Known, 0 casts: Hamstring and Wing Clip need 5 yd, and the add a melee dealer reaches is already slowed. 9 of the 11
  Storm Bolts (Arms, Fury) went at an add a tactic slow or root had already hit (the not-slowed need held). Death Grip:
  `WalkingAddGripTarget` found no barrier'd add at least 5 yd nearer the well than the death knight. The adds are met
  26-66 yd out, as in run 49.

## Files
| file | what |
|---|---|
| `wing1-tq.stage`, `wing1-tr.stage`, `wing1-ts.stage`, `wing1-tu.stage`, `tr-retire.stage` | the rosters |
| `tactic_counts.py`, `tactic-counts-<n>.txt` | tactic casts per bot, spec and spell for encounter n, and their verification |
| `pull-encounter-<n>.txt`/`.json` | encounter reports with the Warcraft Logs reference |
| `pull-notes-<n>.txt` | run 32's `pull_notes.py`: stages, Amani at the well |
| `amani-share-<n>.txt` | run 49's `amani_share.py`: Amani damage by role, crowd control casts (verification rows) |
| `dsl/native/`, `dsl_vocab.patch` | the changed rotations, the compiler vocabulary addition |
