# Roadmap 357 phase 2 — Archaeology GAMEPLAY LOOP + spell scripts

Ported from `third-party-cores/stefalwow` @ `33d5265bc037` (the `feature/archaeology` /
`evry/master-track/archaeology` merge), on top of phase 1 (`a37214a945dd`). Slice `arch-p2`,
branch `slice/arch-p2`.

## New files (verbatim; md5 matches the mine)
- `src/server/game/Server/Packets/ArchaeologyPackets.h` + `.cpp` (the `SurveyCast` SMSG packet).
- `src/server/scripts/Custom/Spells/spell_archaeology.cpp` — `go_archaeology_find` GameObjectAI,
  `spell_archaeology_survey`, `spell_archaeology_solve` (md5 1182f4a5b0381f1c36cf18936a9250c0).

## Shared files (fork archaeology hunks applied to our bots tree)
- `scripts/Custom/custom_script_loader.cpp`: `AddSC_archaeology_spell_scripts()` declared + called
  (our file is the fork's minus its other scripts).
- `Entities/Player/Player.cpp`:
  - `#include "ArchaeologyPackets.h"`.
  - `SPELL_ARCHAEOLOGY_STANDING_ON_IT = 210837` in the file-local `enum PlayerSpells`.
  - `CastRequest.Weight -> spell->m_customArg` forwarding in the client-cast prepare of
    `Player::CastSpell`, right after the `CastRequest.Misc` copy.
  - the 15 loop functions verbatim: `HandleArchaeologySurvey`, `CanUseArchaeologyFind`,
    `OnArchaeologyFindLooted`, `_UpdateArchaeologySurveyIndicator`, `ReplaceResearchSite`,
    `InitializeResearchSites`, `GetCurrentResearchProject`, `GetCompletedResearchProjects`,
    `EnsureResearchProject`, `InitializeResearchProjects`, `CanCastResearchProjectSpell`,
    `CanSolveResearchProject`, `ConsumeResearchProjectSolveResources`,
    `CompleteResearchProjectSolve`, `RecordCompletedProject`, `AdvanceResearchProject`.
  - seeding call sites: end of `SetSkill`, `_UpdateArchaeologySurveyIndicator()` after
    `CheckAreaExplore()` in `UpdatePosition`, and the `InitializeResearch{Sites,Projects}()` calls
    interleaved with the research loads in `LoadFromDB` (fork order).
- `Entities/Player/Player.h`: the public/private declarations, forward decl
  `struct ArchaeologySolvePlan;`, and the private `PendingArchaeologyFind` struct +
  `Optional<PendingArchaeologyFind> _pendingArchaeologyFind` member.
- `Entities/Object/Object.h` / `.cpp`: the fork's `SummonGameObject` hunk — the
  `ObjectGuid privateObjectOwner = ObjectGuid::Empty` parameter on both overloads and the
  `go->SetPrivateObjectOwner(...)` line (needed for the private archaeology find GameObject; the
  fork's Player code passes the owner GUID).
- `Loot/LootMgr.cpp` + `Spells/SpellEffects.cpp`: the fork's `SPELL_EFFECT_CREATE_LOOT`
  MiscValue-keying hunks (kept GLOBAL, decision 7).

## Acceptance (slice `arch-p2`)

A. Build + boot. Deployed binary banner:
```
binary   : TrinityCore rev. a37214a945dd+ 2026-10-07 07:41:53 -0700 (slice/arch-p2 branch) (Linux, x86_64, Release, Static)
```
Boot:
```
Loading Archaeology research data...
World initialized in 0 minutes 8 seconds
>> Loaded 5284 C++ scripts in 267 ms
```

B. The three missing-script warnings are GONE. Whole-`Server.log` counts:
```
0	does not exist in the core
0	go_archaeology_find
0	spell_archaeology
```

C. Seeding. Character `Trailbot` (guid 6) given Archaeology skill 794 via a `character_skills` row +
relog (`.bots logout`/`.bots login`). `SaveToDB` then wrote 36 rows (9 surveyable continents x 4):
```
SELECT COUNT(*) FROM character_research_site WHERE guid=6;  ->  36
researchSiteId	progress	findX	findY
150	0	-6043.95	-3242
243	0	-13231.4	274.978
251	0	1201.32	-1087.51
... (36 rows) ...
```

D. Survey-cast smoke: NOT drivable headlessly in this slice. The console exposes only the
   restricted GM table (`help` lists `account/ahbot/bots/character/.../server/tele/...`); there is
   no `.cast`, no `.setskill`, and `.debug` carries no cast/effect subcommand, so a player-initiated
   `CMSG_CAST_SPELL` (spell 80451) cannot be injected from the console. The full client-side survey
   proof is phase 3's job (per the brief) — not faked here. The server-side wiring is proven by B
   (the `spell_archaeology_survey` / `go_archaeology_find` / `spell_archaeology_solve` scripts are
   registered — they are no longer reported missing) and C (the seeded sites carry the `findX`/`findY`
   the survey reads).

E. `DBErrors.log`: no archaeology errors (the only `research` matches are the pre-existing
   `spell_gen_profession_research` inscription spell warnings).

## Console limitation (this slice)
`cast`, `setskill`, `go` are absent from the console command table; seeding was done by writing the
skill row and relogging the bot, and the survey cast is left to the client (phase 3).
