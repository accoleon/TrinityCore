# Raw windows of the rares and treasures set

| file | md5 | content |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1378p/bots-events.sqlite.zst` | 5d8c6fdb0079f36d8bf84994642acfbc | bot events of every run |
| `$RUNTIME_ROOT/evidence/i1378p/Server-all.log.zst` | 43181b7a1ec0185a7180879c5d3187a7 | Server.log of all server starts |
| `$RUNTIME_ROOT/evidence/i1378p/Bots-all.log.zst` | 92905ce95d659f0892fa4e0100f6560f | Bots.log of all server starts |
| `$RUNTIME_ROOT/evidence/i1378p/Server-round2.log.zst` | c18cbecb44fd72f14c09985e80052b17 | Server.log of the starts after the tap change |
| `$RUNTIME_ROOT/evidence/i1378p/Bots-round2.log.zst` | 724d609bf0eec2e93e5d6b546b1a3247 | Bots.log of the same starts |
| `$RUNTIME_ROOT/evidence/i1378p/console-round2.txt` | 5f10b87cc40e6cbb7ac8f00d1c7e0a31 | console lines and answers of the pet kill, the missing victim and the later fights |
| `$RUNTIME_ROOT/evidence/i1378p/master.json` | 506b84de8dc360344cffeda374fb5f80 | the achievements' rares and treasures with quests, criteria and points |
| `$RUNTIME_ROOT/evidence/i1378p/spells.txt` | dde8c0818a39519cc073d9c8be845b0c | facts of the rares' abilities |
| `$RUNTIME_ROOT/evidence/i1378p/zfix.json` | 6351cfd37f1a1a4acc18c6074a98e5bc | heights read from the server's collision |

`$RUNTIME_ROOT/evidence/i1378p/scripts/` holds the generator of the four migrations (`gen_zone.sh`) and the test scripts. `pet_tap.py` and `hunt_zone2.py` drive the later fights, `self_tick.py` the kill by Ash'an's own potion, `no_spell_fights.py` counts fights without a damage spell.
