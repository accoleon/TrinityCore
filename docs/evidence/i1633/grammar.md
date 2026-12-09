# Stage file grammar

A stage file (`<name>.stage`, UTF-8) describes the end state of a set of bots. The worldserver
parses and validates the whole file, then converges every bot to it asynchronously, one lane per bot.

## Lexical

- `#` to the end of a line is a comment (except inside a `simc` value, where SimulationCraft's own
  `# ...` bag-item lines are also comments and are ignored). Blank lines are ignored.
- A block starts at column 0 (`defaults`, `template`, `bot`, `party`, `raid`). Its properties are the
  following lines indented by any whitespace. A `simc`/`gear` property opens a nested block: the lines
  indented deeper than it.
- Keywords and race/class/spec/gender/slot words are case-insensitive. A race, class or spec name
  matches its DB2 name (ChrRaces, ChrClasses, ChrSpecialization) with spaces, hyphens, underscores and
  apostrophes removed: `NightElf`, `night-elf`, `deathknight`, `DeathKnight`, `BeastMastery`.

## Blocks

```
defaults                         # properties every bot gets unless it sets its own
  <property>...

template <TemplateName>          # a named property set; not a bot
  <property>...

bot <Name>[,<Name>...] [<word>...] [from <TemplateName>]
  <property>...

bots <count> [<word>...] [from <TemplateName>]   # <count> bots with generated names
  <property>...

party <Leader>,<Name>,...        # up to 5; formed after every named bot is ready
raid  <Leader>,<Name>,...        # up to 40; converted to a raid, then the rest invited
```

- **Header words** (`bot`/`bots` line) are resolved by vocabulary, in any order: a race, a gender
  (`male`/`female`), a class, a spec of that class, and a number (the level).
  `bot TankA Human Male DeathKnight Blood 90`.
- **A name list** (`bot Aria,Bren,Cael from Healer`) stamps the same block once per name. Names follow
  the game's character-name rules (letters only); a name the rules refuse is a validation error.
- **Precedence**, lowest first: `defaults`, the template, the `simc` block's level/race/spec/talents, the
  header words, the bot's own property lines.

## Properties

| property | end state |
|---|---|
| `level <n>` | the bot is exactly level n |
| `spec <name>` | the active specialization |
| `talents <export string>` | the Blizzard talent loadout export string, decoded against the spec's tree; the bot's talents are exactly that loadout |
| `gear provision [tank\|healer\|dps] [normal\|heroic\|mythic\|mplus <n>\|raid]` | `BotGearMgr::ProvisionOnCommand`'s set |
| `gear` + nested SimulationCraft slot lines | the equipped set is exactly the listed slots; unlisted equipment slots are emptied |
| `simc` + nested SimulationCraft profile | a pasted `/simc` export: its `level`, `race`, `spec`, `talents` and slot lines; other keys (`region`, `server`, `role`, `professions`, `checksum`...) are ignored |
| `goal <goal>` | `.bots goal`'s goal |
| `at <game_tele name>` / `at <map> <x> <y> <z> [<o>]` / `at quest <id>` / `at creature <entry>` | the bot's position |
| `chromietime <timeline\|off>` | the Chromie Time era |
| `quests rewarded <id>...` | each quest is rewarded |
| `quest <id> held [<n>/<max> ...]` | the quest is in the log, its objectives at the given counts in objective order (`StorageIndex`); no counts = just accepted |
| `quest <id> complete` | the quest is in the log with every objective complete |
| `.bots <verb> ...` | an escape line: run as the console command, in this bot's lane, after the bot's state is applied, in file order |

Quests the file does not name are left as they are.

### SimulationCraft slot lines

`<slot>=[<name>],id=<itemId>[,bonus_id=a/b/c][,enchant_id=n][,gem_id=a/b][,crafted_stats=a/b][,crafting_quality=n][,context=n]`

Slots: `head neck shoulder back chest shirt tabard wrist hands waist legs feet finger1 finger2 trinket1
trinket2 main_hand off_hand`. Unknown keys on a slot line are warnings, not errors.

## Validation (before any bot is touched)

Every name and id is resolved: race/class/spec/gender, the spec belongs to the class, the race can be
that class, the level is in range, item ids, bonus lists, enchants, gems, the item fits its slot and
class, quest ids and objective indexes, game_tele names, templates, the talent string decodes for the
spec, party/raid members are bots of the file and the party size is legal. Any error refuses the
whole file, listing every error with its line number; `.bots stage check <file>` runs this pass alone.

## Execution order per bot

create (or reuse) as a staged bot -> login -> level -> spec -> talents (wait until applied) -> gear ->
quests -> chromietime -> position (wait until the teleport ends) -> goal -> escape lines. A `party`/`raid`
block runs once every bot it names has finished its lane.

## Results

- `/logs/stage/<file>.out`: one line per action as it finishes,
  `L<lineNo> <ok|fail|refused|timeout|exists> <ms> <bot> <action> | <reply>`, where lineNo is the file
  line the action came from; then one summary line per bot,
  `<bot>: <created|reused>, level 90, Blood, talents 42/42, gear 16/16 ilvl 678, quests 3 rewarded 1 held, at Dornogal, goal none`.
- `Bots.log` ends the run with
  `Stage '<file>' done: <n> lines, <ok> ok, <fail> failed, <refused> refused, <timeout> timed out, <ms> ms`
  (n = actions).

## Saved character state (properties a save writes; a stage file may use them too)

| property | end state |
|---|---|
| `bags` + nested lines `<bag>.<slot>=,id=<item>[,count=<n>][,bonus_id=a/b][,enchant_id=n][,gem_id=a/b]` | bag 0 is the backpack (slots from `INVENTORY_SLOT_ITEM_START`), bags 1-4 the equipped bags; the bag containers themselves as `bag1=,id=<item>` ... `bag4=`. With a `bags` block the carried items are exactly the listed ones (bank untouched) |
| `money <copper>` | the money |
| `reputation <factionId> <standing>` | the faction's standing value (one line per faction) |
| `currency <currencyId> <amount>` | the currency amount (one line per currency) |
| `skill <skillLineId> <value>/<max>` | a profession or secondary skill at that value and maximum |
| `spells <spellId>...` | learned non-talent spells (riding, recipes, class quest spells) are known; never used to stage the spell a test exercises |
| `route "<guide key>" step <n>` | the bot's guide route and step (`.bots guide stage`'s staging) |
| `alliance` / `horde` (header word) | the faction of a race that has both |

## Saving a character

`.bots stage save <file> <char>[,<char>...] [as <Name>[,<Name>...]]`

- Writes `<LogsDir>/stage/saved/<file>` (on a slice and on live: the worldserver's logs folder; no DB write).
- An online character is read from memory; an offline one from its saved rows, with the same output.
- A bot keeps its name unless `as` gives one; a player character needs `as` (a new bot name), never its own.
- Characters saved together that share a group get a `party`/`raid` block.
- The header comment holds the stack, the time (UTC), each character's guid, the bot's stop reason (`bot_stopped`) and route.
- The command replies at once `Stage save '<file>' started: <n> characters`. An offline character's rows are read
  asynchronously, after the bot's own logout save has committed. The file is written to `<path>.tmp` and renamed
  when complete, then Bots.log gets `Stage save '<file>': <n> characters, <m> lines -> <path>`; a failure logs
  `Stage save '<file>' failed: <reason>`.
- The header comment names each character as `# <name> guid <n> ...`.
- Staging a saved file on a slice and saving it again gives the same file, except the header comment.
