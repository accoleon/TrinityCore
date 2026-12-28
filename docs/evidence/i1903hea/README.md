# Heals, absorbs and self-heals beside the logs

The plain (not critical) heals and the shields of the four parties of set `zba` beside the logs 24504698, 26218741, 27700909, 27915621.

- `heal-hits-<log>.txt`: every heal and shield by specialization (`mplus-compare heal-hits --ref run:<log>`).
- `natures-guardian-<log>.txt`: which heals Nature's Guardian 227034 follows; `beacon-24504698.txt`: which heals a beacon copies.
- `healing-tide-other-logs.txt`: Healing Tide Totem's plain heal in other logged keys, by members healed.
- `mplus-compare-heal-hits.patch`: the `heal-hits` command, for the root repository (`git apply`).

`ours` is the telemetry of the set the calling session holds; no raw window was taken here.
