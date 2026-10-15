# Item 540 - SqlDetail volume + account-wide save churn

Changes
- MySQLConnection.cpp: the 4 success echoes `[N ms] SQL: / SQL(p):` are TC_LOG_TRACE (errors untouched). Logger.sql.sql=2 unchanged.
- CollectionMgr.{h,cpp}: dirty flags _toysDirty/_heirloomsDirty/_mountsDirty/_appearancesDirty/_illusionsDirty/_outfitsDirty,
  set where an entry is added/changed (and at load for appearances/illusions/outfits, whose defaults are not necessarily stored),
  cleared in the Save*. Favorite appearances and warband scenes already used per-row state, unchanged.
- Player.{h,cpp}: m_savedAccountTaxiMask; _SaveAccountTaxiMask skips the REPLACE when the serialized mask is unchanged
  (primed at load when the merged mask equals the stored warband row).

Measurements (20 bots, account 2, windows start at server boot; Appender.SqlDetail level temporarily 1 in the slice conf to see TRACE)
- Baseline (old binary, ~7.4 min, rotated file): item_appearances 23247 (3140/min), account_mounts 1601 (216/min), warband_taxi_mask 113 (15.3/min)
- After ((a)+(b), 9.1 min): item_appearances 5020 (550/min, -82.5%), account_mounts 360 (40/min, -81.5%), warband_taxi_mask 24 (2.6/min, -83%).
  The remaining count is the one-time first save per session (dirty after load), ~24 saves x 206 rows; steady state writes none.
- Default config after: SqlDetail.log has 0 `SQL(p):`/`] SQL:` lines, 26958 startup per-row detail lines remain
  (e.g. "Table 'gameobject_loot_template' Entry 85067 does not exist but it is used by Gameobject 281104").
- Persistence (temporary test-only console command, reverted, not committed): `bots testlearn 459 2072` on a bot:
  before app577(blob18 bit1)=0 mount459=0; after saveall 1/1 in login DB; after docker restart of worldserver still 1/1.
- No crashes: RestartCount 0, 0 Missing name/ASSERT/SIGSEGV.
Note: baseline window was cut by the 10 MB SqlDetail rotation, hence the rotated file; rates are per minute.
