# item 1777a: merge check of 7c88a9d858 onto bots tip f4e0effc4c

- `unit-tests.txt`: BUILD_TESTING=1 in the slice builder; [bottarget] 93/17, [botposition] 115/4, [botsoak] 604/9, [botorder] 53/7, whole binary 2347 assertions in 149 test cases, all passed.
- `encounter-123/124-ref.*`, `orders-by-kind-nekzali.txt`: smoke, two Nek'zali pulls (stage suffixes pa, pb), merged build, auto strategy.
- `before-tip-twinfangs/` (encounters 119, 120, bots tip as working copy of the slice), `after-merged-twinfangs/` (121, 122),
  `orders-by-kind-twinfangs-{before,after}.txt` (windows of the pairs), `orders-by-kind*.sql`.
- `merged-crash{1,2}-backtrace.txt`: both Nek'zali attempts that preceded the smoke pair (single raid each) ended in a worldserver SIGSEGV in
  `Unit::UpdatePetCombatState` <- `Unit::SetMinion` <- `Minion::RemoveFromWorld` <- `Unit::CleanupsBeforeDelete` <- `ObjectGridCleaner` <- `Map::UnloadGrid`.
- `RAW-WINDOWS.md`.

Twin Fangs n=5 (kill seconds, deaths): before 210.5/0, 227.0/2, 225.6/0 (e0744adb08, clean pair) and 221.9/0, 251.8/1 (bots tip f4e0effc4c);
after 224.6/0, 231.8/0, 247.4/0 (92bbf339de, clean pair) and 264.7/0, 228.5/0 (merged 7c88a9d858).
Median before 225.6, after 231.8 (+2.8%); worst 251.8 and 264.7; deaths 3 and 0.
