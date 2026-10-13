# Item 479 - guide kind zone|side gate

## What
- `bot_guide_map.kind ENUM('zone','side') DEFAULT 'zone'`, derived by
  `sql/updates/characters/master/2026_10_13_02_characters_bot_guide_map_kind.sql` (idempotent: guarded ALTER + one
  UPDATE, rules in the file header, first match wins). Result in the slice: zone 131, side 493 (of 624 rows).
  Full side list: `side-keys.txt`.
- C++: `BotGuideCandidate::Side` loaded via `CHAR_SEL_BOT_GUIDE_MAP` (`(kind = 'side')` as column 7);
  `SelectRouteInternal` skips side candidates when level < CONFIG_MAX_PLAYER_LEVEL (both passes, counted in
  `RouteRefusals::SideCount`, DEBUG line per candidate, INFO summary "N side guide(s) refused" when pass 1 fails);
  `BotGuideMgr::IsSideGuide`; `BotQuestMgr::ResumeRouteCursor` drops a side cursor for a levelling bot (INFO).
- Next-chain: every guide that is a source or target in `bot_guide_next` is zone by rule 5 (query: only zone rows
  join), so `BotGuideMgr` ~785-833 and the route-end path need no change; a successor that is side cannot exist.
  They still call SelectRoute on fallback, which is gated.

## Orchestrator action (root-repo tooling, slice cannot write it)
The bands file does `DELETE race=0 + INSERT`, giving new rows the default `zone`; the derive must run after it. In
`tools/guide-compiler/import-routes.sh`, after the `bands` block (line ~105), add:
```
kind="$tree/sql/updates/characters/master/2026_10_13_02_characters_bot_guide_map_kind.sql"   # or the landed tree path
[ -s "$kind" ] && dbq -i "$container" "$db" < "$kind"
```
(`$tree` = the live tree dir the importer knows; alternatively copy the file to
`local_sql_fixes/characters/2026_10_13_02_characters_bot_guide_map_kind.sql` and mirror the `bands` block.)
Gotcha found: a backslash in a SQL `LIKE` pattern is the escape char - the file uses LOCATE/LEFT.

## Evidence (slice guidekind479)
- Trailbot (L31) cursor set to `Pandaria (10-70)\Operation: Shieldwall` step 3 with SQL (worldserver killed first), restart:
  `Bot 'Trailbot' (level 31) persisted guide '...Operation: Shieldwall' is a side guide, dropping the cursor and selecting a zone guide`
  then `selects off-map guide '...Cataclysm (10-70)\Deepholm (30-70)'`, `starting guide route ... Deepholm (30-70)` and
  `character_bot_route` row 6 = Deepholm.
- 422 DEBUG lines `Bot guide candidate '...' skipped for a level-31 bot: it is a side guide` in Bots.log.
- Not demonstrated: the INFO summary "side guide(s) refused" (only fires when pass 1 returns nothing).
- Checked side: Shieldwall, Hundred-Fathom Lure, Kyrian `Blueprint:*`, `(Story Only)`, `Peak of Serenity\Monk Daily`,
  Midnight `Extra Storylines`. Checked zone: Azsuna, Westfall (5-70), The Jade Forest (10-70), 15 Starter Guides,
  7 Midnight `(Full Zone)` zones.
## Review point
Midnight `Full Zones` keys: all 7 zone-kind rows listed under Midnight (80-90) via rule 4 (Full Zones dir); an
`Arator's Journey`/`Coiled Isle` Full Zone entries are zone too (same dir) - check in side-keys.txt that none are missing you want.
