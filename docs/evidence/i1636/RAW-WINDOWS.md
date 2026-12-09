# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1636/`

| file | md5 | what |
|---|---|---|
| `bots-events.sqlite` | c91290d89959a39a18a1e3538b34a7fe | slice i1636 bot events, both arms (`white-hits.sql` reads it, `white-hits.out` is its output) |
| `Server.log` | 7686f16027c4f1e0df864c656a796d88 | slice i1636 worldserver log of the AP/6 boot |

Staging (GM, slice i1636): `staging.lines` run line by line on the console (`staging.out`): Daelin created with
`.bots create Daelin 1 3`; `.bots goal <bot> none`; `.character level <bot> 90`; `.bots spec`; gear from
`docs/evidence/i1385/run9/gear-staging.lines` (bots branch). Bots teleported to Dornogal (map 2552) beside the
Dungeoneer's Training Dummy row; each arm is three 60 s rounds of `.bots summon <bot> 225983 1` per bot (a
Dungeoneer's Training Dummy, level 80, armor 377, that the bot fights until it despawns).

Arm A (AP/3.5): slice rev 12a86d627d, unix 1796780940..1796781192. Arm B (AP/6): slice rev c73025631b,
unix 1796781273..1796781496. `attack-ap3.5.txt` / `attack-ap6.txt` are `.bots gear <bot> 0` read during each arm
(item level, attack power, weapon damage, sheet damage, target armor reduction).

Warcraft Logs: `wcl-perhit.py.txt` (rankings page 1, top item levels) wrote `wcl-ulatek-top-ilvl.tsv`;
`wcl-perhit2.py.txt` (item-level window) wrote `wcl-ulatek-ilvl.tsv`. Both through `tools/lib/wcl.py`, raid finder
Ula'tek (encounter 3492, difficulty 1).
