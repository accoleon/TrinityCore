# Item 829: per-update accounting on spans and segments

Slice `slice-829-acct`, binary `56fe69260f1a`, event log schema v3, run_id 2. Staged by GM (`.bots teleport` to
Goldshire, `.bots guide stage`) on `Leveling Guides\Classic (1-70)\Eastern Kingdoms\Elwynn Forest (1-70)`:
A = Capp at step 8 (walk Goldshire -> Stormwind, Osric Strang), B = Galthis at step 13 (rewound to the chain's
earlier steps, then fought Kobold Tunnelers at Fargodeep), C = Berniy at step 8 then `.bots logout` mid-walk.

- `acceptance.sh` - the brief's checks 1-5 and the vplan's checks 1-3 as SQL against `bots-events.sqlite`.
- `acceptance-output.txt` - its output after the run, plus the newest `BOTPERF bot_activity` / `quest_update_bot`.
- `bot-events.md.patch` - the `docs/bot-events.md` change (root repo, applied by the main session).
- `RAW-WINDOWS.md` - the archived SQLite file and BOTPERF lines.
