# Raw windows of the rares and treasures set

| file | md5 | content |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1378p/bots-events.sqlite.zst` | 9c17e8bb6c707e9aa26f38de1bf37589 | bot events of every run |
| `$RUNTIME_ROOT/evidence/i1378p/Server-all.log.zst` | 43181b7a1ec0185a7180879c5d3187a7 | Server.log of all server starts |
| `$RUNTIME_ROOT/evidence/i1378p/Bots-all.log.zst` | 92905ce95d659f0892fa4e0100f6560f | Bots.log of all server starts |
| `$RUNTIME_ROOT/evidence/i1378p/Server-round2.log.zst` | 4e1fe79774efc6814d763a14dbfa40e1 | Server.log of the starts after the tap change |
| `$RUNTIME_ROOT/evidence/i1378p/Bots-round2.log.zst` | 928eec9126d8a3930e0f11b6d584baa6 | Bots.log of the same starts |
| `$RUNTIME_ROOT/evidence/i1378p/console-round2.txt` | 29849e79bb8a1e5508d322a6ce068581 | console lines and answers of the pet kill, the missing victim and the later fights |
| `$RUNTIME_ROOT/evidence/i1378p/master.json` | 506b84de8dc360344cffeda374fb5f80 | the achievements' rares and treasures with quests, criteria and points |
| `$RUNTIME_ROOT/evidence/i1378p/spells.txt` | dde8c0818a39519cc073d9c8be845b0c | facts of the rares' abilities |
| `$RUNTIME_ROOT/evidence/i1378p/zfix.json` | 6351cfd37f1a1a4acc18c6074a98e5bc | heights read from the server's collision |

`$RUNTIME_ROOT/evidence/i1378p/scripts/` holds the generator of the four migrations (`gen_zone.sh`) and the test scripts. `pet_tap.py` and `hunt_zone2.py` drive the later fights, `no_spell_fights.py` counts fights without a damage spell.
