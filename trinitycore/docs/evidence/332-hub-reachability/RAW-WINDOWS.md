# RAW-WINDOWS - 332-hub-reachability

Raw windows this set produced, kept out of the tree per the release tree's rule (a raw `*.log`/`*.png`
never lives in `trinitycore/docs/evidence/`). Every citation below is **slice-local and ephemeral**: it
lives under `stacks/active/slice-hub332/` and is destroyed when the slice is reaped (`op=rm` removes
the slice's `client-evidence/` and `logs/`). The finding itself is in `README.md`; these rows record
what the raw bytes were and their md5 so the claim can be re-derived from the recipe.

| window | repo-relative path (slice-local) | md5 | bytes |
|---|---|---|---|
| box 11800107 (Inbox open) | `stacks/active/slice-hub332/client-evidence/20261008-155540-box-11800107.png` | 420b1f59914bbb2ce2f391744a5c957b | 1165113 |
| box 11800113 | `stacks/active/slice-hub332/client-evidence/20261008-155547-box-11800113.png` | d9ee47dbb363e439a79d729cc781ef0b | - |
| box 11800117 | `stacks/active/slice-hub332/client-evidence/20261008-155553-box-11800117.png` | 6e919a858dc146fda0bbeea4abd39f8b | - |
| box 11800123 | `stacks/active/slice-hub332/client-evidence/20261008-155600-box-11800123.png` | 13b0f369ba9dc94d20db1845ed66401a | - |
| npc Innkeeper Jovia | `stacks/active/slice-hub332/client-evidence/20261008-155607-npc-Innkeeper Jovia.png` | a3db93e3ebd8693b128ae4543d4a3160 | - |
| npc Auctioneer Vynna | `stacks/active/slice-hub332/client-evidence/20261008-155615-npc-Auctioneer Vynna.png` | 7516788a64256d20a457d866462fb4ec | - |
| npc Skymaster Skyles | `stacks/active/slice-hub332/client-evidence/20261008-155623-npc-Skymaster Skyles.png` | 4a654284f48cfa30e40fe3c287969272 | - |
| npc Archmage Celindra (trainer frame) | `stacks/active/slice-hub332/client-evidence/20261008-155631-npc-Archmage Celindra.png` | 52500c01ce5a51326b904f07c26cdc0a | - |
| the worldserver GM.log the tables parse (whole run) | `stacks/active/slice-hub332/GM-full.log` | 567c5f1eff548989750bf21976ba89ee | - |
| GM.log as captured after the mailbox sweep | `stacks/active/slice-hub332/GM-mailboxes.log` | - | - |

The `README.md` tables quote the GM.log position lines verbatim (position-after-previous-command), so
the fall/stand verdict is reproducible without the raw file; the archived shots are the interactive
evidence named in `README.md`'s interaction table.
