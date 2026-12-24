-- The runtime image has no `sql/old`: without these include rows the updater does not look for the archive directories, and without
-- the ARCHIVED rows it does not report their files as missing.
DELETE FROM `updates_include` WHERE `path` LIKE '$/sql/old/%';
DELETE FROM `updates` WHERE `state` = 'ARCHIVED';
