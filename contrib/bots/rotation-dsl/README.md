# rotation-dsl — the build step from the DSL to `bot_rotation_strategies` rows

`contrib/bots/rotations/` is the **source** of the bot rotation strategies. This tool is the **build
step**: it loads every `.dsl` under that tree, validates each file against the executable grammar
(`contrib/bots/rotation-dsl/dslcheck.py`) *and* against its own name, and emits the SQL that adds or
updates one `characters.bot_rotation_strategies` row per file.

It is not an importer; the native rotations are hand-maintained. **A tuning edit is a `.dsl` edit**
and this tool is what turns it into a row.

## The grammar

This directory is the DSL's home. `dslcheck.py` **is** the specification - an executable reference
parser, not prose - and `dsl_vocab.py` declares the gate vocabulary the importers emit against.
The compiler here runs
every published file through it, and the C++ evaluator implements the same productions. One rule per
line, first match wins, `#` starts a comment:

```
when <expr> -> <action>

expr    := ternary
ternary := or ( '?' expr ':' expr )?
or      := and ( 'or' and )*
and     := not ( 'and' not )*
not     := 'not' not | cmp
cmp     := add ( ('<=' | '>=' | '<' | '>' | '==' | '!=') add )?
add     := mul ( ('+' | '-') mul )*
mul     := atom ( ('*' | '/') atom )*
atom    := '(' expr ')' | gate | number | symbol
gate    := NAME [ '(' expr {',' expr} ')' ]        # args are expressions, not only numbers
quant   := ('any' | 'count' | 'first') '(' set ',' expr ')'
                                                   # `first` returns the first matching element (a unit)
action  := 'cast' id [target] [empower] [pool] | 'pet_cast' id [target]
         | 'cast_at' id 'at' target [empower]       # the position form; the evaluator
                                                    # falls back to 'cast' with no position
         | 'start_attack' target ('else' target)*    # an ordered chain; the first available wins
         | 'noop'                                    # fire nothing (an explicit idle rule)
         | 'cancel_cast'                             # interrupt the bot's in-flight cast
                                                     # (no id, no target)
         | 'cancel_channel'                          # end the bot's current channel and stand
                                                     # it up from a food or drink aura (no id,
                                                     # no target)
         | 'use_item' category [number]              # drink|food|heal_potion|mana_potion|
                                                     # healthstone, on the bot itself
empower := 'empower' number                         # release an empower spell at
                                                     # rank N (omitted = max); literal id only;
                                                     # the engine refuses a non-empower spell or
                                                     # N outside its stage count at load
pool    := 'pool'                                   # on `cast` only, after any `empower N`:
                                                     # when the rule's gates pass and the core
                                                     # refuses the cast only for lack of power,
                                                     # the rotation ends its tick on this rule,
                                                     # so no lower rule spends the power the
                                                     # rule waits for; the executor logs one
                                                     # `Combat.rotation.pool` span (open when the
                                                     # wait starts, closed when the spell is cast
                                                     # or the rule stops matching); any other
                                                     # refusal falls through to the next rule;
                                                     # a target block refuses it
target  := 'victim' | 'current_target' | 'untaunted' | 'interruptible' | 'kick'
         | 'lowest_ally' | 'lowest_mana_ally' | 'group_tank' | 'attacker'
         | 'nearby_enemy' | 'self' | 'focus' | 'party_member'
         | first '(' set ',' expr ')'                # the aggregate's element is a unit, so a target too
         # … or any *pointer gate*: a `dsl_vocab.GATES` name declared `kind == 'ptr'`
         # (`lowest_friend`, `cc_target`, the `dispel_*` walks, …) - one production, no
         # per-token list, so `at <pointer-gate>` names the family's own unit picks.
```

* **`party_member`** is the one target whose
  *candidate list* is filtered by the rule's own gates: the party's tank while it is inside the
  rule's band, else the lowest-health member, skipping anyone not actually hurt, already carrying
  the rule's aura-missing aura, or already the target of a heal in flight
  (`BotRotationMgr::ResolvePartyHealTarget`). It is **not** `lowest_ally` — a healer rotation's aura
  gate must move to the next candidate, not veto the single member the target already picked.
* A bare gate in a boolean position is truthiness (`in_combat`, `knows(871)`, `has_aura(12975)`).
* **Arithmetic over value gates is allowed**, so a computed guard such as
  `(victim_hp * 100) / victim_max_hp <= 20` needs no engine special case.
* **Aggregates**: `any(<set>, <expr>)` and `count(<set>, <expr>)` over the family's loop shapes
  (`for (auto const& a : ctx.bot.raw().combat.attackers) if (… ) return true`), where the element's
  fields are unqualified inside the quantifier (`any(attackers, max_hp >= 5000000)`).
  `party_members` iterates the bot's group members **plus the bot itself**, so
  `count(party_members, hp_pct <= 60) >= 2` reads the family's `WoundedFriendCount` and
  `any(party_members, dispellable(1))` its `MagicAfflictedAllyCount`; the element carries
  `hp`/`max_hp`/`hp_pct`, `mana`, `role`, `spell_id`, `is_casting`,
  `is_self`, `is_ranged`, `is_harmful`, `dispel_type` and `dispellable(<dispel type>)`. **Those are element
  fields**, not standalone gates: they name anything only unqualified inside a quantifier, over
  the element's own unit. `map_id` is *not* one - it is the bot's own map, the same map every
  member of the group is on.

  Every element field is declared in `dsl_vocab.ELEMENT_FIELDS` and `dslcheck.py --check-engine`
  compares that set against the engine's `GATES[]` rows whose third column is `true` (the
  `ElementField` dispatch `Evaluate` reaches before the scalar path). The declaration is not
  cosmetic: a bare name inside `any`/`count`/`first` is read off the element **only when the
  engine answers it there**, so a name the family reads off a member but the engine has no element
  case for silently reads the *bot* instead - which is why the cross-check is an invariant rather
  than a comment.
* **`first(<set>, <expr>)`** is the third aggregate form. Where `any` answers a bool and
  `count` a number, `first` **returns the first element** of the set whose expr holds - a unit, so
  it is accepted in *target* position as well as in an expression atom:
  `cast 20473 first(party_members, not has_aura(53563))` is the family's `DoBeaconOfFaith` (the
  first member lacking the beacon aura). The set name is validated by the same `SETS[]` check as
  `any`/`count`.
* **Spell-id gates.** `pet_has_spell(<spell id>)`, `pet_is_summon_of(<summon spell id>)` and `charges(<spell id>)` take a spell id, like
  `cd_remaining`/`find_pet_aura`: `pet_has_spell` closes the family's two-emitter pet idiom (two
  mutually exclusive guarded rules, one per emitter) and `charges` reads the bot's banked charges
  for that spell (the family's `BARBED_SHOT >= 2`). `pet_is_summon_of` is 1 iff the bot's pet has the
  creature entry of that spell's `SPELL_EFFECT_SUMMON_PET` effect (the core's own same-pet test, set
  synchronously, unlike the spellbook `pet_has_spell` reads, which a pet loads asynchronously).
* **`in_flight(<spell id>, ...)`** counts the bot's own launched casts of any listed spell id (up to eight) whose
  missile has not hit yet: the Spell is in `SPELL_STATE_LAUNCHED` with a travel time on the caster's event queue
  until its last target is processed. It is SimulationCraft's `hot_streak_spells_in_flight` when given the
  Fire spells that can crit into Hot Streak! (`in_flight(11366, 133, 257541, 2948, 431044)`).
* **`noop`** is an action that fires nothing: `when is_alive -> noop` is the family's
  `AlwaysAlive -> DoNothing`, kept so a rotation ends with an explicit idle rule instead of "no rule
  matched". It takes no spell id and no target.
* **`cancel_cast`** is an action that interrupts the bot's in-flight cast and
  emits nothing, with no spell id and no target - the counterpart of the family's `e.cancel_cast()`
  (`DoCancelHealForSwap` in 7 specs: Disc/Holy Priest, Mistweaver, Holy Paladin, Resto Druid, …).
  The engine implements it as `ActionKind::CancelCast` (as `noop` is `ActionKind::Noop`); the
  declared side lives here.
* **`cancel_channel`** is an action that ends the bot's current channel (Recuperate's heal
  channel 1231418) and stands it up from a food or drink aura, with no spell id and no target. It
  is a rotation action only; a target block refuses it. `_shared/recovery.dsl` fires it first, once
  `ready_for_combat` holds while the bot is resting.
* **`ready_for_combat`** is a boolean gate with no argument: the spec's `ready` condition (the header
  directive below, default `_shared/ready.dsl`) holds. It is usable in rotation rules and in
  target-block rules.
* **`use_item <category>`** uses the strongest usable item of a consumable
  category (`drink`, `food`, `heal_potion`, `mana_potion`, `healthstone`, `flask`, `damage_potion`; `ITEM_CATEGORIES` in
  `dslcheck.py`) from the bot's bags on the bot itself, and falls through to the next rule when none
  is usable (empty bags, item cooldown, its aura already up). No item id and no target: the engine
  picks the item, so vendor stock (Phase 3) needs no DSL change. An optional on-use spell id names
  the item taken when carried (`use_item damage_potion 1295132`); the rotation's unnamed damage
  potion rules then leave that one to it while the bot carries a second kind. The rules are in
  `_shared/recovery.dsl`; `self_mana_pct` (100 for a bot without mana) is its companion gate.
* **`carries(<category>)`** is the number of usable items of a `use_item` category in the bot's
  bags; its argument is the category name, not an expression. The mage and warlock spec files use
  it to conjure food/drink (190336) or a healthstone (6201) inside a rest when the bags hold none.
* **A pointer gate is a target.** A gate `dsl_vocab.GATES` declares `kind == 'ptr'` is both an
  expression atom (its truthiness, e.g. `lowest_friend`) and a valid action target - `cast 774
  lowest_friend` is the same production as `cast 774 victim`. The parser derives the target set
  from the gate table (`dslcheck.POINTER_GATES`), so a new pointer gate is declared once and both
  positions accept it.
  `first(<set>, <expr>)` is the one other non-name target (the aggregate bullet above): a fixed
  production, not a table row.
* **… and it takes its arguments there too**. `cast 527 dispel_candidate(1)`,
  `cast 96231 kick_target(in_battleground or in_arena, 5)` and `cast 8921
  enemy_without_my_aura(8921, 40)` are one production: the engine's `ParseTarget` parses the call
  with `ParseExpr`, the declared arity applies in both positions, and the *same* gate body answers
  the predicate and the cast - so the cast lands on the member the rule's predicate picked, instead
  of an argument-less alias that could only answer a coarser pick. A gate whose selection reads
  nothing (`victim`, `untaunted_enemy` with no argument) is still spelled bare.
* **The typed dispel gates read their argument too**. `self_dispellable(1|2|3|4)`,
  `target_dispellable(1|9)` and a unit element's `dispellable(N)` answer whether the unit carries an aura of
  the core `DispelType` N that the bot's dispel takes off (`HasDispellableOfType`): a harmful aura on a
  friend, a beneficial one on an enemy. `target_dispellable(9)` is an enemy's enrage, and
  `first(nearby_enemies, dispellable(9))` picks the enraged one. All declare arity 1.
  A row that takes an enrage off reads `enrage_target(spell)` instead: the party's removals are shared out over the enraged enemies
  (`BotEnrageRules::Assign`), and one waits while deaths near the enemy are about to add stacks. A tank's rotation keeps a cooldown for the
  stacks with `enrage_surge_ms(N)`: the time until the enrages of the enemies on it add N % of one creature's damage together.
* `symbol` is an enum constant the family compares against (`role == tank`).
* **A derived spell** is a bare name whose value the engine resolves off the bot itself
  (`BotRotationMgr.cpp`'s `DERIVED_SPELLS[]`, e.g. `taunt`); it is legal wherever an id is, as an
  action's id and as an expression atom (`ready(taunt)`). The Voidspark value-helper picks
  add one name per purpose - `corruption`, `soulstone`, `immolate`, `shadowstep`,
  `roll_the_bones`, `shuriken_storm`, `bloodlust`, `blade_dance`, `demon_spikes`, `fiery_brand`,
  `fel_devastation`, `sigil_of_flame`, `throw_glaive` - each resolved to the known variant, and
  where the source requires it, only while `ready`.
* **The gate vocabulary** is `dsl_vocab.py`'s `GATES` (`name -> (kind, arity)`) - the one declared
  table the importers emit against. A gate an importer emits that is not declared there is reported
  as engine surface to add; a genuinely new gate is a `dsl_vocab.py` entry *plus* one predicate in
  the evaluator's `GATES[]` (C++), never a rotation-local invention. The mapper's own `ctx.*` → gate
  mapping stays with its importer (`tools/voidspark-compiler/aplmap.py`).
* `dslcheck.py` also refuses a gate, symbol or quantifier set the **engine** does not carry, because
  the loader (`BotRotationMgr::Load` → `BotRotationDsl::Parse`) refuses such a rotation all-or-nothing
  per `(strategy, spec)` — a typo that got past the parser would cost a spec its whole rotation
  at the next boot. The declared vocabulary lives in `dslcheck.py`
  (`ENGINE_GATES`/`ENGINE_SYMBOLS`/`ENGINE_SETS`, from `dsl_vocab.GATES` plus the mapper's derived
  names and the quantifier element fields) and
  `python3 contrib/bots/rotation-dsl/dslcheck.py --check-engine` re-reads `BotRotationMgr.cpp`'s own
  `GATES[]`/`SYMBOLS[]`/`SETS[]`/`DERIVED_SPELLS[]` **and `TARGET_TABLE`** (the pointer gates the
  parser accepts as targets, so a gate name must also resolve as an engine target) and reports any
  name the two sides disagree about. `--check-engine [<BotRotationMgr.cpp>]` accepts a path, so a
  slice can check its own worktree's copy.
* **Arity is read from the engine, not declared here.** `GATES[]` rows carry an optional fourth
  column (the minimum arguments the gate's body reads); `dslcheck` loads it and refuses a call with
  fewer — a call like `has_aura()` otherwise parses and the body answers `Args.empty() ? 0`, i.e. a
  rule that is silently always false. `--check-engine` prints how many gates declare one, so the
  state is visible instead of assumed.
* **Spell ids are checked against the client's DB2** (`spellcheck.py`, also `compile_dsl.py
  --check-spells`): every literal id is a `SpellName` row, a spell a rule casts or asks about with
  `knows`/`ready`/`affordable` belongs to the file's class and not only to another spec of it, and an
  `empower R` is a stage the spell has. `--check-engine` runs it after the engine comparison when
  `dev-tools/wowdb2` and its data are reachable (it prints `check-spells: skipped` otherwise) and fails
  on an `exists`, `empower`, `other-class` or `other-spec` finding; `no-owner` (an item, racial or
  trigger spell) is only counted.

### Spell ids: numbers and derived names

A spell id is normally the literal one the client data carries (`cast 318038`). It may instead be a
**derived spell** — a name the engine resolves against the bot itself at evaluation time, so one rule
line serves every class that has the ability:

```
when in_combat and role(tank) and untaunted_enemy and ready(taunt) -> cast taunt untaunted
```

`taunt` is the bot's own class taunt, read from its class-ability data (`SkillLineAbility` rows whose
spell carries `SPELL_EFFECT_ATTACK_ME`, gated by the ability's own level, lowest id wins). The monk's
Provoke is the **one documented exception**: its only effect is a bare `SPELL_EFFECT_DUMMY`, and its
taunt effect is on the script-cast 116189, which is not a class ability — so much the worse for
discovery, and the reason is in the C++. A derived name is legal wherever an id is: as an action's id
and as an expression atom (`ready(taunt)`, `knows(taunt)`). A class **without** a taunt resolves it to
`0`, which every gate (and the cast path) answers false for, so a rule like the one above is inert
where it cannot apply. The vocabulary is `BotRotationMgr.cpp`'s `DERIVED_SPELLS[]`, and
`dslcheck.py --check-engine` cross-checks it exactly like the gate table.

**A gate's id is not always the spell its rule casts.** `weapon_imbued(<id>)` asks "does a weapon
already carry the temporary enchant this spell applies", so it names the spell that *carries* the
enchant. For the two shaman imbues that is the enchant spell the core script casts (334302 Windfury /
334294 Flametongue), not the imbue itself: 33757 and 318038 are a bare `SPELL_EFFECT_DUMMY` with no
relation in the data to their enchant, so the rotation names it.

## Usage

From the tree root (`trinitycore/` or a slice's `tree/`):

```
python3 contrib/bots/rotation-dsl/compile_dsl.py                       # validate + report; writes nothing
python3 contrib/bots/rotation-dsl/compile_dsl.py --verify-migrations   # the generated migration == the source
python3 contrib/bots/rotation-dsl/compile_dsl.py --migration             # regenerate <id>_characters_bot_rotation_generated.sql in place
python3 contrib/bots/rotation-dsl/compile_dsl.py --out FILE (--write | --check)   # the whole table, for a fixture or a diff

python3 contrib/bots/rotation-dsl/dslcheck.py FILE.dsl [FILE.dsl ...]   # one file, or an importer's draft rotation
python3 contrib/bots/rotation-dsl/dslcheck.py --check-engine [BotRotationMgr.cpp]   # engine vocabulary, then the DB2 spell check
python3 contrib/bots/rotation-dsl/compile_dsl.py --check-spells [--quiet]   # the DB2 spell check alone (--quiet: no no-owner lines)
```

The root repo's `tools/rotation-dsl/dslview.py` prints each rotation as a priority list with spell
names from DB2; it reads this tree.

| flag | meaning |
|---|---|
| `--dir` | the DSL tree (default `<tree>/contrib/bots/rotations`) |
| `--migrations` | the characters migrations (default `<tree>/sql/updates/characters/master`) |
| `--migration [FILE]` | regenerate the one `<id>_characters_bot_rotation_generated.sql` in place: both tables dropped and created, then every row; `FILE` only when the file does not exist yet, under an id from `wow-sql-migration next` |
| `--verify-migrations` | exit 1 when the generated migration differs from the source (one `stale:` line per row, with its `.dsl`), when two generated files exist, or when another migration writes `bot_rotation_strategies` / `bot_target_strategies` |
| `--out FILE` | the whole table's SQL, for `--write`/`--check` |
| `--write` | write `--out`; without it the run is a report |
| `--check` | compile to a temporary file, diff it against `--out`, and re-read the emitted SQL |
| `--quiet` | no per-row listing (and no empty-rotation note); refusals and the diff still print |

Exit code **1** on any refusal, a stale row, or a `--check` difference; **0** otherwise.

## What a row is

One file, one row. The header directives are the row's own columns, in the DDL's order (the same
order the engine's `CHAR_SEL_BOT_ROTATION_STRATEGIES` reads), and the rules are its `rotation` text:

| directive | column | absent means |
|---|---|---|
| `strategy` (required) | `name` | — (and it must equal the file's directory) |
| `spec` (required) | `spec_id` | — (and it must equal the filename's leading number) |
| `comment` | `comment` | `''` (the column is `NOT NULL`) |
| `threat_ceiling` | `threat_ceiling` | `NULL` — inherit `Bot.Assist.ThreatCeiling` |
| `threat_ceiling_aoe` | `threat_ceiling_aoe` | `NULL` — inherit `Bot.Assist.ThreatCeilingAoe` |
| `hold_tank_swing` | `hold_tank_swing` | `0` (the column's `DEFAULT`) |
| `wait_for_attack_ms` | `wait_for_attack_ms` | `NULL` — inherit `Bot.Assist.WaitForAttack` |
| `out_of_melee_rotation` | `out_of_melee_rotation` | `0` |
| `posture` (`melee` or `ranged`) | `posture` | `NULL` — the engine's class/spec posture (`BotAI::ResolveCombatPosture`); a party tank or healer role still wins over the row |
| `posture_from <spell id>` | `posture_from` | `NULL` — the row's `posture` always applies; with an id, it applies once the bot knows that spell and the engine's role/class posture holds before |
| `melee_while_aura <spell id>` | `melee_while_aura` | `NULL` — the row's `posture` always applies; with an id, the bot fights in melee while it carries that aura (`BotRotationMgr::StrategyRangedPosture`) |
| `boss_melee_from <spell id>` | `boss_melee_from` | `NULL` — a boss encounter puts a `posture melee` healer in the healer band; with an id, the healer keeps its melee posture in a boss encounter while it knows that spell (`BotAI::IsMeleeHealer`) |
| `ready <condition>` | `ready` | the one line of `_shared/ready.dsl`; never NULL |
| — | `rotation` | the file's rules, one per line; never NULL |

The DDL is the compiler's `DDL` table, emitted at the top of the generated migration: a column change is an
edit of `DDL` and `COLUMNS` (and the engine's SELECT), regenerated like a rotation edit.
It does check the two widths the server would otherwise truncate or reject:
`name` ≤ 32, `comment` ≤ 255, and `spec_id` inside `int unsigned`.

The emitted SQL is deterministic - one `INSERT` per row with every column, then its target mappings,
ordered by `(name, spec_id)`, with no counts or timestamps in the header - so two runs are byte-identical,
a `--check` diff is about content, and two branches' edits of different rows touch different lines of the
generated migration and merge without a conflict.

## The naming rule

```
contrib/bots/rotations/<strategy>/<spec>_<slug>.dsl
```

* the directory is the `strategy` directive (a row is looked up by `(name, spec_id)`);
* the filename's leading number is the `spec` directive; `0` is the strategy's "any" row;
* the rest of the filename is a non-empty slug - the human label a reviewer reads;
* one file per `(strategy, spec)`: two files claiming one row refuse the build rather than the
  later one silently overwriting the earlier.

The compiler refuses a run where the file's name disagrees with the file's content, because a file that says one thing and is called another is a review trap.

## The pipeline

```
native rotations (hand-maintained) ────────────────────────────────────────────────┐
                                                                                   ▼
contrib/bots/rotations/<strategy>/<spec>_<slug>.dsl     ◄── tuning and refinement happen HERE
        │ compile_dsl.py --migration: regenerates sql/updates/characters/master/<id>_characters_bot_rotation_generated.sql
        │ in place - both tables, schema and every row
        ▼
the .dsl edit and its migration, one commit on the slice branch; the worldserver updater applies it at boot
        ▼
BotRotationMgr::Load → one row per (name, spec_id)
```

The source and the generated migration are one branch's files, so a rebase merges two slices' edits of
different rows cleanly; when both edit the same row the generated file conflicts like the `.dsl` does, and
rerunning `--migration` after resolving the source resolves it. The updater re-applies the generated file
whenever its content changes, so a fresh database and one that applied an earlier version end with the same
rows. The promotion guards run `--verify-migrations` on every batch the merge queue integrates, so a stale
generated file, a `.dsl` edit without its regeneration, or another migration writing the tables fails the
head that brought it.

A tuning edit is live only after its migration is applied and the worldserver restarts.

## Adding a strategy or a spec

1. `mkdir contrib/bots/rotations/<strategy>` and copy a sibling file to
   `contrib/bots/rotations/<strategy>/<spec>_<slug>.dsl`; edit the header (it is the whole policy) and
   the rules.
2. Add a `<strategy>/0_<slug>.dsl` file if the strategy should carry an "any" row: resolution walks
   exact `(name, spec)` → `(name, 0)` → refuse, so a strategy with no matching row plays nothing.
3. Run `compile_dsl.py --migration` (the pipeline above), commit the generated file with the `.dsl`,
   and watch the worldserver's `Bot rotation manager …` line.

`.bots strategy <bot> <name>` and `Bot.Rotation.Strategy` pick *which* strategy a bot plays; this
tree decides what each strategy *is*.

## The `--check` contract

`--check` never writes `--out`. It:

1. validates the whole tree exactly as a real run does (any refusal → exit 1, and no diff is
   attempted);
2. renders the SQL and **re-reads it back**: every emitted `INSERT` is parsed again, and the rotation
   it carries (with MySQL escapes undone) must equal the file's rules character for character;
3. re-parses every emitted rotation through `dslcheck.parse` - the text in the DB, not the file it
   came from, is what the engine will read;
4. re-checks on its own that no `(name, spec_id)` row is emitted twice;
5. byte-compares the rendered SQL with `--out` when that file exists: any difference is a stale
   artifact, printed as a unified diff, exit 1. A missing `--out` is not a difference (there is
   nothing stale to ship) - it prints that it does not exist yet and exits 0.

`--migration` runs the same re-read on the file it writes.

## Refusals

Every problem of the run is printed (`file:line: what` plus the offending line and a `fix:` hint);
one refusal refuses the *whole* run - nothing is written. The classes:

| what | example message |
|---|---|
| the grammar rejects a rule or a header value | `…/73_x.dsl:3: unknown action 'nuke' (expected one of ['cast', 'cancel_cast', 'cast_at', 'noop', 'pet_cast', 'start_attack']) (fix: correct the rule; …)` |
| a required directive is missing | `…/73_x.dsl:1: missing required directive 'spec' (fix: add the directive to the header, …)` |
| the directory disagrees with `strategy` | `…/wrongdir/73_x.dsl:1: directory 'wrongdir' disagrees with `strategy native` … (fix: move the file under native/ or change the directive …)` |
| the filename disagrees with `spec` | `…/73_x.dsl:2: filename says spec 73 but the file says `spec 74` (fix: rename it to 74_protection.dsl, …)` |
| the filename is not `<spec>_<slug>.dsl` | `…/protection73.dsl:2: filename 'protection73.dsl' is not <spec>_<slug>.dsl …` |
| two files claim one `(strategy, spec)` | `…/73_b.dsl:2: row (native, 73) is already claimed by …/73_a.dsl (fix: one file per (strategy, spec) …)` |
| the tree holds no `.dsl` at all | `no .dsl files under … - nothing to compile` |

A row whose rotation has **no rules** is *not* a refusal - a strategy may deliberately carry a row
that plays nothing (the importer emits one such baseline) - but it is never silent: the report names
it (`note : 1 row(s) have an empty rotation …`).

## Comments in the rotation

The compiler **keeps** the file's `#` comment lines in the `rotation` text (in file order, next to the
rules they annotate). A rotation's reader treats `#` as a comment and requires every other non-blank
line to parse (`BotRotationDsl`; same rule as `dslcheck.py`), so a tuner's note -
including an importer's provenance block - survives
into the DB row. Backslashes, quotes and newlines are escaped for the server's default `sql_mode`
(`\\`, `\'`, `\n`), which is what `--check`'s read-back undoes.

## The `ready` condition

A spec file may carry one `ready <condition>` header line. The condition is the rule grammar's
expression (what stands between `when` and `->`), for example `ready self_hp_pct >= 60`. The
compiler writes it to the row's `ready` column (`TEXT`, never empty) and the engine evaluates it
as the `ready_for_combat` gate. A file without its own line takes the default from
`contrib/bots/rotations/_shared/ready.dsl`, which holds exactly one `ready <condition>` line plus comments:
`self_hp_pct >= 80 and self_mana_pct >= 95` (`self_mana_pct` reads 100 for a bot without a mana pool,
so the mana half holds for it). The compiler reads that file directly; `include` refuses it. A
`ready` condition that names `ready_for_combat` is refused, since it defines that gate. `--check`
re-reads every row's `ready` value from the emitted SQL and parses it.

## Shared blocks (`include`)

`include _shared/<name>.dsl` is the one compile-time directive: the compiler
turns the line into a `# include ...` comment, keeps every refusal's line number, and splices the
block's lines (comments kept) after it. The block lives under a `_`-prefixed directory of
`contrib/bots/rotations/` (the walk skips those), holds rules only (a directive or a nested include is
refused) and is checked with `dslcheck.parse`. `dslcheck.py` run alone on a spec file does not
expand it and reports the `include` line; `compile_dsl.py` is the check for a file that includes.

## Target blocks (`_targeting/`) and the `target` directive

The target layer (`BotTargetMgr`) decides what an open-world questing bot
attacks; what it plays is DSL too. A **target block** is `contrib/bots/rotations/_targeting/<block>.dsl`:
rules only (no directive, no include), first match wins, and the only verbs are

* `engage <target>` - the victim (a named target such as `attacker`, or a ranking below);
* `rest [mana] <pct>` - stand still out of combat while health (or, with `mana`, mana) is under `<pct>`
  (the quest controller's rest window; the rotation's recovery rules cast Recuperate, eat and drink
  meanwhile, and the `eating` / `drinking` gates hold the rest until the food or drink is done);
* `rest ready` - stand still out of combat until `ready_for_combat` is true (the spec's `ready`
  condition); the entry condition of the rule says when the rest starts, `ready` when it ends;
* `noop` - hold the bot this tick.

A block that matches nothing **yields**: the guide step walks, waits or interacts as it always did.
The engine keeps one fight at a time: a pick stays while it lives unless an earlier rule wants another
or a candidate is `Bot.Target.SwitchYd` nearer, and a pick no rule matches any more is kept for
`Bot.Target.KeepPickMs` while it stays about where it was.
A rotation refuses `engage`/`rest`, and a block refuses every rotation verb but `noop`
(`dslcheck.parse(text, targeting=True)`, the engine's `ParseMode::Targeting`).

Its vocabulary, beside every gate a rotation has:

| kind | names | what |
|---|---|---|
| sets | `attackers` | the live creatures attacking the bot or its pet |
| | `party_fights` | creatures fighting a party member within `Bot.Assist.Leash` |
| | `in_the_way` | hostile, experience-giving creatures at most `Bot.Target.MaxLevelAbove` above the bot (no elite while solo, none in another player's fight, never a creature the step itself uses, casts on or clicks) within their aggro range + `Bot.Target.AggroMargin` (capped at `Bot.Target.AggroCap`) or on the approach corridor (`Bot.Target.CorridorLength` x `CorridorHalfWidth`); for a level grind, the grind area's at-level creatures; empty while a scripted event or an escort holds the bot |
| | `objectives` | the step's objective creatures (kill targets, item droppers; a bound group's open rows together) within 120 yd and its sticky kills within `Bot.Questing.StickyKillRadius`; empty while grinding or held |
| | `in_range` | for a ranged posture, what it can open on from where it stands: the `in_the_way` creatures (without its aggro-reach and corridor limits) and the `objectives` within the bot's engage stand-off and in its line of sight; empty for melee and while a scripted event or an escort holds the bot |
| rankings | `nearest(set, expr)`, `lowest_hp(set, expr)` | the matching element nearest the bot / with the least health |
| | `edge(set, expr)` | among the matching elements within `Bot.Target.EdgeWindow` yd of the nearest, the one with the smallest `pack`, then the nearest |
| element facts | `distance`, `pack`, `is_objective` | yards from the bot; hostiles within `Bot.Target.PackRadius` of it; an objective entry |
| bot facts | `caught`, `reach` | an attacker has stayed on the bot (in melee or from range) `Bot.Target.CaughtMs`, the bot is dazed, rooted or out-paced, or it is fighting a creature it engaged itself; the engage stand-off in yards, else 5 |
| | `leaving` | the grab_and_go situation's leaving phase holds - after the grab with an attacker still on the bot, or a break-off from an attacker above `Bot.Target.MaxLevelAbove` (or, while solo, an elite that is not the step's own objective) - and the bot is not fighting back; also a rotation gate, read by `_shared/leaving_<class>.dsl` |

A strategy file maps the layer's situations to blocks with one header directive per situation:

```
target objective_area lowest_health_in_reach
target travelling avoid_unless_caught
target grinding lowest_health_in_reach
target grab_and_go grab_and_go
```

Each mapping is a `characters.bot_target_strategies` row `(strategy, spec_id, situation, block,
rules)`, emitted after that file's rotation row: a `DELETE` of the file's `(strategy, spec_id)`
mappings, then one `INSERT` per directive, the block's text inlined. The engine resolves a bot's
block as `(strategy, spec)`, then `(strategy, 0)`, then the same two for `Bot.Rotation.Strategy`,
then a built-in copy of the shipped defaults. A directive naming no block in `_targeting/` refuses
the build. The DDL is `2026_10_22_07_characters_bot_target_strategies.sql`.

## What this tool deliberately does not do

* **It never talks to MySQL.** It emits SQL text; applying it is a migration's job (the pipeline). The `--check`
  round-trip is over the *text*, and a scratch-database load is a manual acceptance step, not a
  build step.
* **It never decides strategy resolution or picks a strategy.** Exact `(name, spec_id)`, else
  `(name, 0)`, else refuse - that is `BotRotationMgr` + `bot_rotation_spec`; the pick is
  `Bot.Rotation.Strategy` / `.bots strategy`.
* **It never edits or re-implements the grammar.** `dslcheck.py` is the specification and the only
  parser here; a rule it rejects is a refusal, never a fix-up.
* **It never writes a `.dsl`.** The Voidspark importer and hand edits do; this tool only reads them.
