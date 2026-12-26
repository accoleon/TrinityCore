# Den of Nalorakk +20: the snow field and the Sentinel of Winter

Route `log-24460440` after its first gather, beside the logged party, and the Sentinel on route `blood`.

| file | what |
|---|---|
| `set.stage` | the wave: 8 parties of `log-24460440` with pulls 1-18 done, 3 of `blood` with pulls 1-28 done |
| `passage-case.stage` | one party for the passage past the first pack of the snow field |
| `guide.patch` | the passage line for `dungeon_guides/den-of-nalorakk.guide`; the compiled rows are in `bots_2_data_bot_encounters.sql` |
| `tables/verdict.txt` | per key: the creatures members woke, the deaths, the Sentinel's fight and who is in it, the squalls |
| `tables/trio.txt` | who struck the three Terra Rumblers that are on no pull |
| `tables/tomb.txt` | Glacial Tomb and Pulverize, ours and the logs |
| `tables/passage-case.txt` | the passage: `passed`, and the case before the start distance was fixed: `not_begun` |
| `tables/sentinel-proximity-logs.txt` | how near logged players stood to the Sentinel before its fight |
| `readers/` | the scripts behind the tables; `lg.py` reads the Warcraft Logs cache |

## Result

5 of 8 parties killed the Sentinel without a wipe (needed: 6). The wave ran at `ff078954add7`. The passage did not open in it: its
way and its start distance were corrected afterwards and checked with one party each, not with a wave.

## Open causes

- The healer is sent to a Rimeshatter circle outside the eye of the Frozen Tempest because Divine Shield would cover it; the cast is
  refused with `SPELL_FAILED_NOT_READY` until it dies there. The three Sentinel wipes begin with this.
- The tank's meeting place can lie at the edge of the aggro reach of creatures that are on no pull.
- Members sit in Glacial Tomb longer than the logged parties and are struck by Pulverize.
