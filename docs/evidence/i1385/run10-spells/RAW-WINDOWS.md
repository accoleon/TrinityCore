# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run10-spells/`

| file | md5 | what |
|---|---|---|
| `bots-events.sqlite` | 36e94e3363e17f895317c28b515bd23e | slice i1385i bot events, every boot of the run (`queries.sql` reads it) |
| `Server.log` | cb5ae004a33d3a7522193341e10cc7cc | slice i1385i worldserver log of the last boot |

`staged-pass.out` is `queries.sql` run against `bots-events.sqlite`; `hrwarr-pet.out` reads the same file.

Staging (GM, slice i1385i, no raid): bots Daelin (created `.bots create Daelin 1 3`, Marksmanship), Wghunt
(Survival), Kevyn (Beast Mastery), Anders (`.bots spec Anders windwalker`), Hrwarr (`.bots spec Hrwarr fury`),
Zenet (`.bots spec Zenet preservation`, rotation pinned); `.character level <name> 90`; gear from
`../run9/gear-staging.lines` (Anders: `.bots gear Anders provision dps mythic`); targets: Dornogal
Dungeoneer's Training Dummy spawns 10001437/10001451/10001458/10001498 and `.bots summon <bot> 225983 1`;
`.bots hurt Zenet 6 60` for the healing check.
