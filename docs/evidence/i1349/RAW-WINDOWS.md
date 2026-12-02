# Raw windows for docs/evidence/i1349 (item 1349)
Archive: stacks/evidence-archive-2026-12-02/docs/evidence/i1349/
Binary 1a385bedc447 (slice/slice-i1349), slice config `Logger.scripts=2,Server` for the Harsh Winter lines.
Each pass follows a worldserver restart (fresh instances); bots-events-passN.sqlite is the event log as of that pass's
end (it accumulates across restarts, so a pass is the rows after its start stamp).

- Pass 1 (start 1796252155845; pull.sh Ka, Kc onto The Winter Squall 4519.33 -5300.5 72.94; pull-far.sh Kb 16 yd back,
  healer first): Server-pass1.log Harsh Winter lines 19317-24018. Kbheal interference_close at 9.0 yd, entered once,
  left at the Squall's death. Kaheal teleported onto the Squall, pulled it and died (its one leave is its death).
  - 86b4de411fdf7035a33a9e080926463b  Server-pass1.log
  - 2e047a642c00df3bd3f5ef094d624e80  bots-events-pass1.sqlite
- Pass 2 (start 1796252291351; pull-far.sh Kb, Kc with the healer teleported before the tank; pull.sh Ka on Frostfang
  4280.83 -5607.62 73.5, the control): lines 19366-23419. The Squall aggroed Kbheal from the 16 yd spot and killed it.
  Control: Kaheal on Frostfang/Territorial Matriarch, `ranged` posture lines at 0 -> 11.1 -> 12.7 -> 10.7 yd (stand spot),
  no interference_close on any target but The Winter Squall.
  - 14dd095196c6bc0dd83614ef5b381b37  Server-pass2.log
  - dee77344abe875c7cfafa62ceb89087b  bots-events-pass2.sqlite
- Pass 3 (start 1796252439651): contaminated - the parties logged back in at their pass-2 positions and were already
  fighting (Kc on its Squall, Ka on the Frostfang pack) when pull-far.sh moved them. Not used for acceptance.
  - a7509ed241ff5daa8d28a00a4ccede4e  Server-pass3.log
  - b037b5d739b4af7ca5e9eddb491d4cd3  bots-events-pass3.sqlite
- Pass 4 (start 1796252814383; all 15 bots teleported to Northshire before the restart; pull-far.sh Ka, Kb, Kc 16 yd back,
  tank first, the others 4 s later): lines 20058-28844. The acceptance pass.
  - 76a3dab3851e44f647b37fc6e1c0d4d2  Server-pass4.log
  - 92138f97c16dfda6b2b5523211838048  bots-events-pass4.sqlite
  - d8769c14bc24a7df72cd7cf1bd851136  events-pass4.txt - events.sql over the pass-4 rows only
  - 8cfc9dcea2886b251e561840ea78c3e3  check-pass4.txt - acceptance.check, 4/4 PASS
