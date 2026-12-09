-- A bot's talent override holds a named build or a client talent export string (a stage file's `talents`
-- line), so the column takes the export string's length (`bot_talent_named_build.export_string`'s).
ALTER TABLE `bot_talent_override` MODIFY `build_name` varchar(1024) NOT NULL;
