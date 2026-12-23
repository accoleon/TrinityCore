# Lightbloom Looming: completed from the world

`sql/updates/world/master/2026_12_23_44_world_lightbloom_looming.sql` adds the quest giver's follow option,
the two trail areatriggers, the Eversong Defender spawn and credit, the Lightbloom Monstrosity spawn and the
arrival areatrigger.

Run: `lightbloom_looming.stage`, one wave of four solo bots (Bloompal guid 95, Bloommag 96, Bloomwar 97 from
step 24 of the Story Only guide; Bloomhun 98 from step 186 of the Full Zone guide). Checks in
`lightbloom_looming.check` (output beside it), events in `quest-events.tsv`, raw logs in `RAW-WINDOWS.md`.

- The three story bots selected option 133725, got all six objectives in order and turned the quest in to
  236903 (turned in at 12:13:18, 12:12:39 and 12:12:01 UTC). No mechanic skip, problem or stop row for 86741.
- Bloomhun got the talk credit at 12:11:14 and moved past step 186 (step order 195 at the read), with the
  first trail objective also credited.

`DBErrors.log` has one line naming a new row. It is the informational line SmartAI prints for any kill-credit
action whose creature also has a kill-credit spell (936 such lines on this boot), and the row loads:

    SmartAIMgr: Entry 36899 SourceType 11 Event 0 Action 33 Kill Credit: There is a killcredit spell for creatureEntry 244261 (SpellId: 1282949 effect: 0)

Action 33 stays: the bots find a credit areatrigger through its action 33 rows.

Estimated: the Monstrosity's 30 s respawn; the areatrigger centres' z is the terrain height (`.bots floors`).
Left out: the dialogue between the trail credit and the defender credit on retail (no source for it).
Not run: the turn-in of the previous quest and the accept at the quest giver (the stage starts past both);
the giver keeps its questgiver flag.

Outside this quest, the same run shows mechanic skips on the quests the bots went on to (86742: creatures
242268, 251871; 87394: creatures 242070-242073, no spawn and no credit).

## The arrival credit's timer row

The enter event does not repeat, and a fight with the Monstrosity can end inside the arrival areatrigger, so the
trigger also credits the players inside it every 2 seconds. `lightbloom_looming.check.out` and `quest-events.tsv` are
from the build before that row. Two later waves of the same stage file, events in `timer-credit-events.tsv`:

- Suffix `b`, the whole migration: `timer_credit.check` passes 11 of 11.
- Suffix `c`, the enter row deleted from the slice's DB so that only the timer row can credit: the three story
  bots stood inside the trigger, got the arrival credit and turned the quest in; the same checks pass 11 of 11.
