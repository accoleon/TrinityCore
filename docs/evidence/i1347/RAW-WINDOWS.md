# Raw windows for docs/evidence/i1347 (item 1347)
Archive: stacks/evidence-archive-2026-12-02/docs/evidence/i1347/

Run 1 (binary 6dfc2bcccb, slice config `Logger.scripts=2,Server` for the Harsh Winter lines):
- e2d76ec18c738a20e9e5e5659c15b0db  Server-run1.log
  - pass 1 (pull.sh: Ka, Kb teleported onto The Winter Squall 4519.33 -5300.5 72.94; Kc on Frostfang 4280.83 -5607.62):
    areatrigger 44242 created 19201 (Ka) / 19532 (Kb); mages entered 1309951 19234 19248 19274 / 19555 19576 19588;
    the Squall's death, everyone left 19835-19844 / 19990-19999 (one enter and one leave per mage)
  - pass 2 (pull-far.sh Kc 16 yd back from the Squall; pull.sh Ka on Frostfang 4336.33 -5635.75): created 20457;
    Kcmageb entered 20479, Kcmagec 20486 (walked in from 16.4 / 16.3 yd); left at the Squall's death 20929-20934.
    Kcheal and Kcmagea fell from the 16 yd teleport spot (z 72.9 over a 57 yd drop, Travel.steer.fall) and stayed below.
- d61aa1a52d9f54a9aeaa3708e8a3c984  bots-events-run1.sqlite - Combat.spacing.posture what=interference_close/_release;
  Combat.rotation.cast_refused result_id=158; Combat.damage.done on The Winter Squall
- c5757e85887ca2ad14f1f520cc5896ca  events-run1.txt - events.sql over that sqlite
- aff0d9967eab1acf95c6bcbec4bc5ce9  check-run1.txt - acceptance.check, 3/3 PASS
