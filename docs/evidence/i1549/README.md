Part 1 (unmodified addon, request direction): blocked = case-insensitive substring of runscript / slashcmdlist / loadstring / devtools_dumpcommand in the request text.
Not blocked: "slash cmdlist", "slash  cmdlist", "Slash".."CmdList" (word built in Lua), &apos; / &#100; entities (not decoded), control. Blocked: xloadstringx (substring), SLASHCMDLIST (case-folded), string.lower("LOADSTRING") (request text itself holds LOADSTRING).
Reply direction is not filtered: the reply to "Slash".."CmdList" carried "SlashCmdList".
Raw table: part1-measure.txt. After fix: blocked.test, RPC.lua.diff. Test evidence log: stacks/active/slice-i1549/client-evidence/blocked-20261208T023117Z.wth.log
