# docs/bot-events.md rows for the i1903bs telemetry (item 1903)

`docs/bot-events.md` lives in the root repository (not in the framework tree), so the slice cannot edit it. The main
session applies these rows to its event table.

Changed row (the `crit` field is new):

| `Combat.damage.done` | `spell` (0 = a melee swing), `target`, `target_guid`, `target_entry`, `amount` (health removed, as `BotCombatMetrics::OnDamage`), `kind` (melee / spell / periodic / other), `killed`, `crit` (the hit was a critical strike: `CleanDamage::hitOutCome` MELEE_HIT_CRIT, which `Unit::DealSpellDamage`, the periodic damage tick and the melee swing set); a pet or guardian adds `source`, `source_entry` - one per hit (`Unit::DealDamage`) of any bot or its pet or guardian, while `Bot.EventLog.HealAmounts` is on |

New rows:

| `Combat.metrics.aura` (tracked) | `what` (apply / remove), `spell`, `tracked` 1, `caster`, `self` (the bot cast it), `stacks`, `max_duration_ms`, `remaining_ms`; remove adds `remove_mode` (AuraRemoveMode) - one per application and removal on a bot of an aura listed in `Bot.EventLog.TrackedAuras` (`Unit::_ApplyAura`, `Unit::_UnapplyAura`), in and out of boss encounters. The encounter book's own `Combat.metrics.aura` rows (speed and defensive auras inside a boss encounter) carry no `tracked` field |
| `Combat.facing.cone` | `spell`, `shape` (cone / line), `enemies` (alive in-combat enemies the bot may attack within the shape's radius plus their reach), `before` (struck at the bot's facing), `after` (struck at the chosen facing), `turned`, `turn_deg`, `radius`, `cone_deg`, `line_width` - before a bot's own (not triggered) cast of a spell with an enemy cone target from the caster (Cleave, Ravage, Breath of Fire) or of Tiger Palm / Blackout Kick with Overwhelming Force 451024 (a line), with 3 or more enemies in reach (`BotAI::FaceConePack`) |

Changed row value: `Combat.spacing.posture` `what` gains `behind_in_hazard` (`target`, `entry`, `radius`, `off_facing_deg`): a
melee damage dealer in reach whose spot behind its target lies in the ground hazard it stepped out of within 6 s keeps its
spot (once per hazard escape).
