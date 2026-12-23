-- Drop the `sql/old` per-expansion archive bookkeeping (docs/build-tooling.md, "Not implemented"
-- item 0).
-- The runtime image no longer ships `install/sql/old` (docker/Dockerfile.trinitycore), so the
-- seven `$/sql/old/<expansion>/world` rows in `updates_include` only make the updater warn
-- `DBUpdater: Given update include directory "..." does not exist, skipped!` once each on every
-- boot, and the 9480 `state='ARCHIVED'` rows in `updates` log one
-- `>> The file '...' was applied to the database, but is missing in your update directory now!`
-- per row, plus `Cleanup is disabled! There were 9480 dirty files ...` (Updates.CleanDeadRefMaxCount
-- is 3, so cleanup never runs and the orphans are never reaped).
-- The two statements belong together. `updates_include` is what makes the fetcher recurse into the
-- archive directories at all (UpdateFetcher::ReceiveIncludedDirectories -> GetFileList), and the
-- `updates` rows are the record of the files those directories used to hold. Either one alone
-- leaves the archive half-known to the updater: the include row alone re-scans, and warns about,
-- directories whose files are gone; the state rows alone are orphans pointing at a directory the
-- updater is no longer told to read.
-- Both statements are idempotent (a second run deletes zero rows). Rows applied from this stream
-- are written RELEASED, never ARCHIVED, so this file cannot delete its own record.

DELETE FROM `updates_include` WHERE `path` IN ('$/sql/old/10.x/world', '$/sql/old/11.x/world', '$/sql/old/12.x/world', '$/sql/old/6.x/world', '$/sql/old/7/world', '$/sql/old/8.x/world', '$/sql/old/9.x/world');
