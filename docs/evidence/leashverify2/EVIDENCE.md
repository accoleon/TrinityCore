# EVIDENCE — slice `leashverify2`: the human leash (261) and the entry settle (263), live (attempt 3)

The code under test is branch `slice/leashverify` (`36b79cd5fc` the code, `9c631d1bc6` its write-up,
`dc2eca2995`/`c622c84a37`/`eb8f232eb8` its two live attempts). This slice is cut from that tip
(`stack.sh new leashverify2 --branch slice/leashverify2 --from slice/leashverify`, worktree

Attempt 2 (`leashverify`) proved the gate, the queue, the entry and the entry settle, and got its one
leash call by distance, but its arms B/C/D never ran: it read the reset as the tank *peeling entrance

## 0. Binary proof

```
binary   : TrinityCore rev. eb8f232eb834 2026-09-29 23:50:20 -0700 (slice/leashverify2 branch)
           (Linux, x86_64, Release, Static)
docker exec wow-leashverify2-worldserver grep -ac 'the human leash' /usr/local/bin/worldserver = 1
docker exec ... grep -ac 'entry settle'                                   = 1
```

Slice-local conf (`stacks/leashverify2/configs/worldserver.conf`): the five keys of items 261/263 at
their code defaults (`HumanLeashYards 15`, `HumanLeashWaitSeconds 180`, `HumanLeashGraceSeconds 30`,

## 1. The geometry gate — PASS, without `--force`

```
window   : 1280x705 at 0,0  floating=''  decorations=False
screen   : 1280x720 (compositor output / X screen)
ok width_is_expected / FAIL size_is_expected / ok origin_is_0_0 / ok undecorated_measured
skew     : [0, 0]  ->  verdict : exact - captures and absolute clicks are trustworthy
```

Every `shot`/`click` below ran with that same line, no `--force`.

## 2. The queue — and the stale tick that costs a run


the previous session's tick through `/reload` (the trap the harness's own `queue` comment warns about;

```
```


```
```

`Bosses Defeated: 0/3`, `Your Role: Healer`; `Enter Dungeon` at (574,301).

## 3. Entry and the entry settle (263) — re-proven

```
```

The human was parked from the landing on, so her case was the settle's own `settle.HumanSleeping` arm —
the leash's machinery, not the safety net — and it called her at the cadence while the settle stood:

```
```

One held movement key (`xdotool keydown w; sleep 0.6; xdotool keyup w`) released it:

```
```


## 4. Arm B — the walk back inside the leash **PASSES**


```
```

She was then walked back **inside** 15 yd with the one method that works — a **held movement key**
(`xdotool keydown w; sleep 1.2; xdotool keyup w`; a world click moves her 0 yd, attempt 2's finding) —
and the run resumed, with the calls stopping:

```
```






```
BotAI: 'Haiden' starts following 'Amelia' (distance 2)
BotAI: 'Haiden' follows in slot 3/4 (chase angle 3.93 rad, tolerance 0.026)
... (repeated) ...
BotAI: 'Haiden' starts following 'Amelia' (distance 2)
```


```cpp
ObjectGuid const leaderGuid = group->GetLeaderGUID();
// The group's leader is the party's anchor whenever it is a real player: ...
if (leaderGuid != me->GetGUID())
    if (Player* leader = ObjectAccessor::FindConnectedPlayer(leaderGuid))
        if (IsRealPlayer(leader))
            return leader;
```

(`if (sBotDungeonMgr->IsDrivingRun(me)) return sBotDungeonMgr->GetMarchAnchor(me);`, documented as "in
a run the tank is the one that walks … it follows nobody itself"). Amelia queued with the Leader role



```
                                         # group_member 0, groups 0, no character on map 34
```



