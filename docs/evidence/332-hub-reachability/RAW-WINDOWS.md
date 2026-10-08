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

## Follow-up pass (slice `slice-hub332b`) - archived at `stacks/evidence-archive-20261008-treedocs/`

These survive the reap: they were copied out of the slice before teardown, to the host path
`stacks/evidence-archive-20261008-treedocs/docs/evidence/332-hub-reachability/` (outside the git tree).
Cite the path + md5; the archived copy is never re-committed.

| window | repo-relative path | md5 |
|---|---|---|
| the worldserver `GM.log` this pass parsed (whole run) | `stacks/evidence-archive-20261008-treedocs/docs/evidence/332-hub-reachability/GM.log` | ff37f66b382dde9ed7cc2081166b002c |
| harness journal dump (the `mailSamples` the Inbox verdicts read) | `stacks/evidence-archive-20261008-treedocs/docs/evidence/332-hub-reachability/final-addon-dump.json` | cedef66c70dec39dd6f00d8e692cf797 |
| spawn interact - Innkeeper Jovia | `<archive>/20261008-162749-npc4-Jovia.png` | a6963a76aa68f8a1e23e28f364897585 |
| spawn interact - Innkeeper Delaniel | `<archive>/20261008-162758-npc4-Delaniel.png` | 48532e07aca8b73ecaff5ad68705a3d9 |
| spawn interact - Ceera | `<archive>/20261008-162807-npc4-Ceera.png` | fd6d2d9caf5d80190e6163b21d228318 |
| spawn interact - Auctioneer Vynna | `<archive>/20261008-162817-npc4-Vynna.png` | 6481e95c690a23f2ca177c461d040078 |
| spawn interact - Auctioneer Jenath | `<archive>/20261008-162826-npc4-Jenath.png` | 9bc6e63fe05d7a7d0a7b6ce4bc4a1137 |
| spawn interact - Auctioneer Feynna | `<archive>/20261008-162836-npc4-Feynna.png` | 66a49b633252e2ce1232f76864de0b8c |
| spawn interact - Auctioneer Caidori | `<archive>/20261008-162845-npc4-Caidori.png` | a9e957bfe33c7ac141e8efd5ea026636 |
| spawn interact - Auctioneer Ithillan | `<archive>/20261008-162855-npc4-Ithillan.png` | 5be5b0b93a8ba641c7f4ecee73f84395 |
| spawn interact - Auctioneer Tandron | `<archive>/20261008-162905-npc4-Tandron.png` | ee2213eb8865ead115744b34b893a090 |
| spawn interact - Guard Captain Goldblade | `<archive>/20261008-162914-npc4-Goldblade.png` | b00263db4447a9571a8a3196afd0a843 |
| spawn interact - Skymaster Skyles | `<archive>/20261008-162924-npc4-Skyles.png` | 5afc28de0f19950bd7ab786036e25ac9 |
| spawn interact - Archmage Celindra (trainer frame) | `<archive>/20261008-162933-npc4-Celindra.png` | 02dd7bc76e7d98de0fe45eb6ba955caf |
| mailbox `near` shots (24 rows, `.gobject near 5` chat + model, pre-click) | `<archive>/20261008-16*-near-118001*.png` | per file (49 kept: 2 per row, 3 for 11800100 - rows were retried until their own `GM.log` line appeared) |

`<archive>` = `stacks/evidence-archive-20261008-treedocs/docs/evidence/332-hub-reachability`. The
Inbox verdicts are the journal's `mailSamples` (`final-addon-dump.json`), and the per-row park
positions are the `GM.log` command lines quoted in `README.md`.

There is **no per-row post-click shot family** in the archive: the post-click state was read from the
harness journal (`final-addon-dump.json`'s `mailSamples`, the `Inbox` column's oracle), not from a
second screenshot per row, and a per-row pixel locator was not extracted (`README.md`, "Not
measured").
