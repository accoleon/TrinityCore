# item 454 NOTES (sky454)

## Cross-slice observer client recipe (works; reusable)
Every slice service shares its db container's netns and talks loopback (portal 127.0.0.1, REST
127.0.0.1:8181, realm 127.0.0.1:8185), so a second slice's client cannot just point its portal at the
target. What worked:
1. `./stack.sh new <obs> --with-client --bots 0 --no-wait`; `docker stop wow-<obs>-worldserver wow-<obs>-bnetserver`
   (frees 127.0.0.1:1119/8181/8185 in the obs netns; db + client stay up).
2. `docker network connect wow-<target>_trinitycore wow-<obs>-db` (obs netns gets 172.18.0.x on the
   target network; target db/servers at `docker inspect` IP, here 172.18.0.2).
3. A loopback relay in the obs netns that survives client-container restarts (launch restarts it):
   `docker run -d --name wow-<obs>-fwd --network container:wow-<obs>-db --entrypoint python3 -v <tree>/docs/evidence/sky454/fwd.py:/fwd.py:ro trinitycore/wowclient:local -u /fwd.py 172.18.0.2`
   (relays 1119 8181 8185). A relay run inside the client container dies on the next `launch`.
4. Target auth DB: `UPDATE realmlist SET localAddress='127.0.0.1'` - the bnetserver treats the obs IP
   (172.18.0.x, its own subnet) as local and handed out localAddress 192.168.1.120 -> the client sat at
   the realm list / "disconnected (WOW51900319)". This was the only real blocker.
5. Second account: target console `bnetaccount create obs@obs obs` (-> game account 38 "4#1"); move a
   character to it (`UPDATE characters SET account=38 WHERE guid=4`), `realmcharacters.numchars=1`,
   an `account_last_played_character` row. Obs `Config.wtf`: `SET accountName "obs@obs"`, drop `accountList`.
6. `./client.sh <obs> launch --portal 127.0.0.1 --account obs@obs:obs` -> char list; click Enter World
   (640,647). `./client.sh <obs> enter-world` does NOT work (it polls the obs slice's own DB).
   Every target worldserver restart drops both clients: relaunch both.
Moving the target's other test@test characters off account 1 (to 3) made Chana the only choice.

## Findings
- Relay: `MovementHandler.cpp` HandleMoveAddImpulseAck; packet `MovementPackets.cpp` MoveUpdateAddImpulse::Write.
- Both arms (Status-only, Status+MovementForce) were accepted by the observer: 2 relays each, no
  disconnect, 0 client error lines, 0 Unprocessed tail. Arm 2 kept (README).
- Not verified: smoothness. The observer camera pointed at the ground (and a "Select Movement
  Keybindings" dialog, plus the harness overlay) - `record` clips do not frame the skyrider.
- `client.sh record` hung after its 30 s (wf-recorder kept running); `docker exec ... pkill -INT
  wf-recorder` then `docker cp <client>:/tmp/rec.mp4` gets the clip. Never `pkill -f "<obs> record"`
  from a Bash call - it matches and kills the calling shell.

## Left
- Visual A/B: launch obs with `--no-harness`, dismiss the keybinding dialog (X at 937,140), turn the
  observer camera to face the skyrider (or `/follow` / target Chana), reduce flight distance so all 4
  relays stay in range, then compare arm clips frame by frame.
- Comment-only change to the handler after the arm-2 build (no rebuild needed for behavior).

## Follow-up run (smoothness)
- Camera recipe and arm 2 verdict (smooth) are in README "Follow-up: smoothness". Arm 1 clip missing.
- Recording traps: (1) `docker exec <client> pkill -INT wf-recorder` leaves stale recorders when it
  does not match; check `pgrep -a wf-recorder` and `pkill -KILL` them before a new take; stacked
  recorders all write /tmp/rec.mp4 -> 261-byte file. (2) A take needs screen damage (wf-recorder wrote 0
  frames of a static scene; mouse-move jitter produced a 1.1 MB file). (3) Never `pkill -f` from Bash.
  (4) The skyrider must `/dismount` before `reset.test`+`surge.test` again, else the mount cast
  dismounts her and no impulse-acks happen. (5) After a skyrider relaunch close the "What's New" dialog
  (640,535), 1128,618, 996,303 before typing, else the chat commands are swallowed.
- Left: arm 1 clip with the same scenario (drop `updateAddImpulse.Impulse = &impulse;`, take with jitter).
