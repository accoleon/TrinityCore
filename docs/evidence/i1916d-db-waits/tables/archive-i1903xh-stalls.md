| thread | cause | stalls | longest ms |
|---|---|--:|--:|
| map_update | waits for a processor (queued more than half) | 38 | 499 |
| map_update | work: not named | 1 | 208 |
| map_update | database wait (sync_db_direct_write) | 1 | 4835 |
| world_maps | work: not named | 85 | 4835 |
| world_tick | waits for the slowest map | 92 | 4835 |
| world_tick | waits for a processor (queued more than half) | 24 | 487 |
| world_tick | work: bot_mgr_update | 10 | 445 |
| world_tick | login of a bot | 9 | 335 |
| world_tick | work: world_after_maps | 1 | 344 |
| world_tick | database wait (sync_db_roster) | 1 | 316 |

rows with a synchronous database call or a route load:
335489325 map_update 2444 4835 {'sync_db_direct_write': 4834}
335718494 world_tick - 316 {'sync_db_roster': 316}
